#include "pch.h"
#include "CursorRenderer.h"
#include "Logger.h"

#include <cstdio>

namespace BetterMagnifier {
namespace {

// Reads a bitmap into a top-down 32-bit BGRA buffer.
bool ReadBitmapBits(HBITMAP bmp, int width, int height, std::vector<uint32_t>& out)
{
    if (!bmp || width <= 0 || height <= 0)
        return false;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = width;
    bi.bmiHeader.biHeight      = -height;    // negative = top-down
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    out.assign(static_cast<size_t>(width) * static_cast<size_t>(height), 0u);

    HDC screen = GetDC(nullptr);
    if (!screen)
        return false;

    const int copied = GetDIBits(screen, bmp, 0, static_cast<UINT>(height),
                                 out.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, screen);
    return copied == height;
}

// A 32-bit cursor bitmap may carry a real alpha channel or may be opaque with
// the AND mask doing the work. Telling them apart needs an actual look: a
// fully-zero alpha channel means "no alpha here", not "invisible cursor".
bool HasRealAlpha(const std::vector<uint32_t>& px)
{
    for (uint32_t p : px)
        if ((p & 0xFF000000u) != 0u)
            return true;
    return false;
}

void PremultiplyInPlace(std::vector<uint32_t>& px)
{
    for (uint32_t& p : px)
    {
        const uint32_t a = (p >> 24) & 0xFFu;
        if (a == 0xFFu)
            continue;
        if (a == 0u) { p = 0u; continue; }

        const uint32_t b = ((p        & 0xFFu) * a) / 255u;
        const uint32_t g = (((p >> 8) & 0xFFu) * a) / 255u;
        const uint32_t r = (((p >> 16)& 0xFFu) * a) / 255u;
        p = (a << 24) | (r << 16) | (g << 8) | b;
    }
}

} // namespace

bool DecodeCursor(HCURSOR cursor, CursorBitmap& out)
{
    if (!cursor)
        return false;

    ICONINFO info{};
    if (!GetIconInfo(cursor, &info))
        return false;

    // GetIconInfo hands over two bitmaps and expects the caller to free them,
    // on every path including the failures below.
    struct Cleanup {
        HBITMAP color, mask;
        ~Cleanup() { if (color) DeleteObject(color); if (mask) DeleteObject(mask); }
    } cleanup{ info.hbmColor, info.hbmMask };

    BITMAP maskBm{};
    if (!GetObjectW(info.hbmMask, sizeof(maskBm), &maskBm))
        return false;

    out.hotspotX = static_cast<int>(info.xHotspot);
    out.hotspotY = static_cast<int>(info.yHotspot);

    if (info.hbmColor)
    {
        BITMAP colorBm{};
        if (!GetObjectW(info.hbmColor, sizeof(colorBm), &colorBm))
            return false;

        out.width  = colorBm.bmWidth;
        out.height = colorBm.bmHeight;

        std::vector<uint32_t> color;
        if (!ReadBitmapBits(info.hbmColor, out.width, out.height, color))
            return false;

        if (HasRealAlpha(color))
        {
            out.pixels = std::move(color);
            PremultiplyInPlace(out.pixels);
            return true;
        }

        // Opaque colour bitmap: the AND mask carries transparency. A set mask
        // bit means "keep the screen", and the colour underneath it is XORed
        // onto what was kept: black leaves it alone, anything else inverts.
        std::vector<uint32_t> mask;
        if (!ReadBitmapBits(info.hbmMask, out.width, out.height, mask))
            return false;

        out.pixels.assign(color.size(), 0u);
        for (size_t i = 0; i < color.size(); ++i)
        {
            const bool     keepScreen = (mask[i] & 0x00FFFFFFu) != 0u;
            const uint32_t rgb        = color[i] & 0x00FFFFFFu;

            if (!keepScreen)
            {
                out.pixels[i] = rgb | 0xFF000000u;
            }
            else if (rgb != 0u)
            {
                if (out.invert.empty())
                    out.invert.assign(color.size(), 0u);
                out.invert[i] = rgb;
            }
        }
        return true;
    }

    // ── Monochrome: hbmMask is 2x height, AND on top, XOR below ──
    out.width  = maskBm.bmWidth;
    out.height = maskBm.bmHeight / 2;
    if (out.width <= 0 || out.height <= 0)
        return false;

    std::vector<uint32_t> both;
    if (!ReadBitmapBits(info.hbmMask, out.width, maskBm.bmHeight, both))
        return false;

    const size_t plane = static_cast<size_t>(out.width) * static_cast<size_t>(out.height);
    if (both.size() < plane * 2)
        return false;

    out.pixels.assign(plane, 0u);

    for (size_t i = 0; i < plane; ++i)
    {
        const bool andBit = (both[i]         & 0x00FFFFFFu) != 0u;
        const bool xorBit = (both[i + plane] & 0x00FFFFFFu) != 0u;

        // AND=0 XOR=0 -> black    AND=0 XOR=1 -> white
        // AND=1 XOR=0 -> transparent
        // AND=1 XOR=1 -> invert the screen. This is the whole I-beam, not its
        //                outline: drawn as white, which it once was, the text
        //                cursor vanished on every white page and input box. The
        //                blend stage does the inversion, see RenderSprite.
        if (andBit && xorBit)
        {
            if (out.invert.empty())
                out.invert.assign(plane, 0u);
            out.invert[i] = 0x00FFFFFFu;
        }
        else if (!andBit)
        {
            out.pixels[i] = xorBit ? 0xFFFFFFFFu : 0xFF000000u;
        }
    }
    return true;
}

void CursorCache::Clear()
{
    m_entries.clear();
}

bool CursorCache::Upload(const std::vector<uint32_t>& pixels, int width, int height,
                         Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& out)
{
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width            = static_cast<UINT>(width);
    desc.Height           = static_cast<UINT>(height);
    desc.MipLevels        = 1;
    desc.ArraySize        = 1;
    desc.Format           = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage            = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA init{};
    init.pSysMem     = pixels.data();
    init.SysMemPitch = static_cast<UINT>(width) * 4u;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    return SUCCEEDED(m_device->CreateTexture2D(&desc, &init, &tex))
        && SUCCEEDED(m_device->CreateShaderResourceView(tex.Get(), nullptr, &out));
}

bool CursorCache::Acquire(HCURSOR cursor, Shape& out)
{
    if (!m_device || !cursor)
        return false;

    if (auto it = m_entries.find(cursor); it != m_entries.end())
    {
        out.srv       = it->second.srv.Get();
        out.invertSrv = it->second.invertSrv.Get();
        out.width    = it->second.width;
        out.height   = it->second.height;
        out.hotspotX = it->second.hotspotX;
        out.hotspotY = it->second.hotspotY;
        return true;
    }

    CursorBitmap bmp;
    if (!DecodeCursor(cursor, bmp) || bmp.pixels.empty())
        return false;

    Entry entry;
    if (!Upload(bmp.pixels, bmp.width, bmp.height, entry.srv))
        return false;

    if (!bmp.invert.empty() && !Upload(bmp.invert, bmp.width, bmp.height, entry.invertSrv))
        return false;

    entry.width    = bmp.width;
    entry.height   = bmp.height;
    entry.hotspotX = bmp.hotspotX;
    entry.hotspotY = bmp.hotspotY;

    if (m_entries.size() >= kMaxEntries)
        m_entries.clear();

    const Entry& stored = (m_entries[cursor] = std::move(entry));

    out.srv       = stored.srv.Get();
    out.invertSrv = stored.invertSrv.Get();
    out.width    = stored.width;
    out.height   = stored.height;
    out.hotspotX = stored.hotspotX;
    out.hotspotY = stored.hotspotY;
    return true;
}

CursorCache::State CursorCache::Current(Shape& out)
{
    CURSORINFO ci{};
    ci.cbSize = sizeof(ci);

    if (!GetCursorInfo(&ci))
        return State::Failed;

    // flags == 0 means the pointer is genuinely hidden — a text field with the
    // caret active, a game that took it. Drawing a sprite then would put a
    // pointer on screen that should not be there, so this is Hidden, not a
    // fault, and the caller must not treat it as one.
    if (ci.flags == 0 || !ci.hCursor)
        return State::Hidden;

    return Acquire(ci.hCursor, out) ? State::Ok : State::Failed;
}

bool WriteCursorBitmapFile(const CursorBitmap& bmp, const wchar_t* path)
{
    if (bmp.pixels.empty() || bmp.width <= 0 || bmp.height <= 0)
        return false;

    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    const DWORD dataSize = static_cast<DWORD>(bmp.pixels.size() * 4);

    fh.bfType    = 0x4D42;   // "BM"
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize    = fh.bfOffBits + dataSize;

    ih.biSize        = sizeof(ih);
    ih.biWidth       = bmp.width;
    ih.biHeight      = -bmp.height;   // top-down
    ih.biPlanes      = 1;
    ih.biBitCount    = 32;
    ih.biCompression = BI_RGB;

    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wb") != 0 || !f)
        return false;

    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&ih, sizeof(ih), 1, f);
    fwrite(bmp.pixels.data(), 1, dataSize, f);
    fclose(f);
    return true;
}

#ifdef _DEBUG
void CursorRendererSelfCheck()
{
    // One pixel of each AND/XOR combination, left to right: black, white,
    // transparent, invert. CreateCursor wants word-aligned rows of one bit per
    // pixel, and 32x32 because the size is not negotiable on every system.
    BYTE andBits[32 * 4]{};
    BYTE xorBits[32 * 4]{};
    andBits[0] = 0x30;   // 0011....
    xorBits[0] = 0x50;   // 0101....

    HCURSOR cursor = CreateCursor(GetModuleHandleW(nullptr), 0, 0, 32, 32, andBits, xorBits);
    BM_SELFCHECK(cursor != nullptr);

    CursorBitmap bmp;
    BM_SELFCHECK(DecodeCursor(cursor, bmp));
    DestroyCursor(cursor);

    BM_SELFCHECK(bmp.pixels[0] == 0xFF000000u);
    BM_SELFCHECK(bmp.pixels[1] == 0xFFFFFFFFu);
    BM_SELFCHECK(bmp.pixels[2] == 0u);

    // The one that matters: not painted at all, and marked for inversion.
    BM_SELFCHECK(bmp.pixels[3] == 0u);
    BM_SELFCHECK(bmp.invert.size() == bmp.pixels.size());
    BM_SELFCHECK(bmp.invert[3] == 0x00FFFFFFu);
    BM_SELFCHECK(bmp.invert[0] == 0u && bmp.invert[1] == 0u && bmp.invert[2] == 0u);

    LOG_INFO("CursorRendererSelfCheck passed");
}
#endif

} // namespace BetterMagnifier
