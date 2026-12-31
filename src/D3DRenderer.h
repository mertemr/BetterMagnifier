#pragma once

// D3D11 magnification pipeline: one swap chain per monitor, a fullscreen
// triangle sampling the captured frame with bilinear filtering.

#ifndef BETTER_MAGNIFIER_D3D_RENDERER_H
#define BETTER_MAGNIFIER_D3D_RENDERER_H

#include <d3d11_1.h>
#include <dxgi1_5.h>
#include <wrl/client.h>
#include <vector>

namespace BetterMagnifier {

struct RenderTarget
{
    Microsoft::WRL::ComPtr<IDXGISwapChain1>        swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv;
    HWND                                           targetWindow = nullptr;
    UINT                                           width  = 0;
    UINT                                           height = 0;

    // Desktop Duplication textures arrive WITHOUT D3D11_BIND_SHADER_RESOURCE,
    // so they cannot be sampled directly. Every frame is copied here first.
    //
    // Per monitor rather than shared, because resolutions differ and a shared
    // texture would have to be recreated whenever two monitors were active.
    //
    // Second job: hold on to the last frame. Desktop Duplication returns
    // nothing when the screen has not changed, and the anchor still needs to
    // be able to move across the previous image.
    Microsoft::WRL::ComPtr<ID3D11Texture2D>          sourceTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> sourceSrv;
    UINT                                             sourceWidth  = 0;
    UINT                                             sourceHeight = 0;
    DXGI_FORMAT                                      sourceFormat = DXGI_FORMAT_UNKNOWN;
};

// =============================================================================
// Rotated outputs
// =============================================================================
// Desktop Duplication hands back the display's UNROTATED mode image. On a
// portrait monitor — a 1080x1920 desktop rectangle driven by a 1920x1080 panel
// rotated 270 degrees — the acquired texture is 1920x1080 and lying on its
// side. Measured, not assumed: DXGI_OUTPUT_DESC.DesktopCoordinates said
// 1080x1920 while D3D11_TEXTURE2D_DESC said 1920x1080, and resampling the
// texture 90 degrees counter-clockwise reproduced a GDI screenshot of that
// monitor exactly (mean |difference| 0.00 per channel).
//
// Everything else in this application — ViewportController, the source rect,
// the cursor sprite, the overlay and its swap chain — works in DESKTOP
// coordinates, which is correct and stays that way. The rotation is absorbed
// here, in the one place that reads the texture: instead of a single UV origin
// plus extent, the vertex shader gets two UV axis vectors, and rotating the
// view is a matter of which way those axes point.
struct SourceUvMapping
{
    float originX = 0.0f, originY = 0.0f;  // UV of the region's top-left corner
    float uAxisX  = 0.0f, uAxisY  = 0.0f;  // UV travelled across the region's width
    float vAxisX  = 0.0f, vAxisY  = 0.0f;  // UV travelled down the region's height
};

// Desktop-space extent of a duplication texture under the given rotation.
// Swapped for ROTATE90/270, identical otherwise.
void DesktopExtentForRotation(DXGI_MODE_ROTATION rotation, UINT texW, UINT texH,
                              long& outWidth, long& outHeight);

// Pure math, which is the point: this is the whole rotation transform and it is
// asserted by D3DRendererSelfCheck without a GPU.
//
// texW/texH are the DUPLICATION TEXTURE's dimensions; srcRect is in DESKTOP
// coordinates and is clamped here, against the desktop extent rather than
// against the texture — those differ on a rotated output, and clamping against
// the wrong one is exactly the bug this replaces.
SourceUvMapping ComputeSourceUv(DXGI_MODE_ROTATION rotation,
                                UINT texW, UINT texH, RECT srcRect);

// The same transform as ComputeSourceUv, in whole pixels instead of UV.
//
// It exists because Desktop Duplication reports which regions it repainted in
// the TEXTURE's coordinates, and the source rect this application reasons about
// is in DESKTOP coordinates. Comparing the two without a transform is the
// rotated-output bug all over again — it would simply be invisible this time,
// showing up as a magnified region that stops repainting on a portrait monitor.
//
// Not clamped: the caller is intersecting rectangles, and clamping a rectangle
// that is entirely outside the texture would move it to the edge and invent an
// intersection that does not exist.
RECT DesktopRectToTextureRect(DXGI_MODE_ROTATION rotation,
                              UINT texW, UINT texH, RECT desktopRect);

// Which boxes to copy from a new duplication frame into the last-frame store.
//
// Returns false for "copy the whole texture", which is the answer whenever
// region copies would not be cheaper or could not be trusted: too many rects
// (one CopySubresourceRegion each), or rects covering most of the texture —
// a fullscreen game repaints everything every frame, and a single CopyResource
// beats the same bytes in pieces. Rects are clamped to the texture; empty ones
// are dropped. True with an empty `out` means nothing in the texture changed.
//
// Pure, like ComputeSourceUv, so D3DRendererSelfCheck can assert it.
bool PlanDirtyCopy(UINT texW, UINT texH, const RECT* rects, size_t count,
                   std::vector<D3D11_BOX>& out);

#ifdef _DEBUG
// Assert-based self-check, run from main. Mirrors ViewportControllerSelfCheck.
void D3DRendererSelfCheck();
#endif

class D3DRenderer
{
public:
    D3DRenderer() = default;
    ~D3DRenderer();

    D3DRenderer(const D3DRenderer&) = delete;
    D3DRenderer& operator=(const D3DRenderer&) = delete;

    bool Initialize();

    // The GPU went away underneath us: a driver reset, an update, an adapter
    // switch. Nothing made with the old device works again, and nothing says so
    // unless asked; every draw simply stops reaching the screen.
    bool IsDeviceLost() const
    {
        return !m_device || FAILED(m_device->GetDeviceRemovedReason());
    }

    // Drop everything and start over on a new device. The caller recreates the
    // swap chains, and whatever else it had made with GetDevice().
    bool Reinitialize();

    bool CreateSwapChainForWindow(HWND hwnd, UINT width, UINT height, size_t index);

    // Stretches srcRect to fill the whole target.
    //
    // srcTexture nullptr means "reuse the last frame", which is what happens
    // when the screen has not changed but the anchor moved.
    //
    // srcRect is in DESKTOP coordinates. rotation is the capture's, and is what
    // turns those into texture coordinates — see SourceUvMapping above. Not
    // defaulted on purpose: a caller that forgets it on a portrait monitor gets
    // a compile error rather than a sideways screen.
    //
    // Returns false when there is nothing to draw; do not Present then.
    bool RenderFrame(ID3D11Texture2D* srcTexture, size_t targetIndex, const RECT& srcRect,
                     DXGI_MODE_ROTATION rotation);

    // Take a copy of a freshly captured frame WITHOUT drawing anything.
    //
    // Split out of RenderFrame so a frame whose changes miss the magnified
    // region can be absorbed without paying for the draw and the Present.
    // Skipping the copy as well is what it looks like it should do and is
    // wrong: the intermediate texture is also the last-frame store the anchor
    // pans across, so a region left uncopied goes stale with nothing left to
    // repaint it. Copying always, drawing sometimes, is the correct split —
    // and on a layered window the Present is the expensive half anyway.
    //
    // Returns false when the texture could not be prepared.
    //
    // dirty/dirtyCount are the frame's changed regions in TEXTURE coordinates,
    // straight from Desktop Duplication. When they are given and the store
    // already holds the previous frame, only those regions are copied; see
    // PlanDirtyCopy for when it falls back to the whole texture. nullptr means
    // "unknown", which always copies everything.
    bool UpdateSourceTexture(size_t targetIndex, ID3D11Texture2D* srcTexture,
                             const RECT* dirty = nullptr, size_t dirtyCount = 0);

    // Drop the last-frame store while its capture is suspended. It would be
    // minutes stale by the time zoom comes back, and drawing it for even one
    // frame shows the user a desktop that no longer exists; it is also a full
    // monitor of VRAM held for nothing. RenderFrame declines to draw until the
    // next captured frame recreates it.
    void ReleaseSourceTexture(size_t targetIndex);

    // Draws a premultiplied-BGRA sprite over whatever RenderFrame just drew.
    // Coordinates are target pixels; the top-left corner, hotspot already
    // subtracted by the caller. Call between RenderFrame and Present.
    //
    // invert XORs the sprite's colour onto the frame instead of painting it,
    // which is what a cursor's inverting pixels ask for: dark over light, light
    // over dark.
    bool RenderSprite(size_t targetIndex, ID3D11ShaderResourceView* srv,
                      float x, float y, float width, float height,
                      float opacity = 1.0f, bool invert = false);

    void Present(size_t targetIndex, bool vSync = true);

    ID3D11Device*        GetDevice()  const { return m_device.Get(); }
    ID3D11DeviceContext* GetContext() const { return m_context.Get(); }

    void RemoveRenderTarget(size_t index);

#ifdef _DEBUG
    // Writes the back buffer to a BMP. Must be called BEFORE Present: both
    // swap effects in use leave the contents undefined afterwards.
    //
    // Why it exists: the overlay is WDA_EXCLUDEFROMCAPTURE, so it does not
    // appear in screenshots and there is no other way to check the render from
    // outside. Set BM_DUMP_FRAME to a path to dump one frame automatically,
    // BM_DUMP_AFTER to choose which frame.
    bool DumpBackBuffer(size_t targetIndex, const wchar_t* path);
#endif

private:
#ifdef _DEBUG
    // Env-driven frame dumping. Called from Present so the cursor sprite is
    // included, since that is composited after RenderFrame returns.
    void MaybeDumpFrame(size_t targetIndex);
#endif

    bool CreateDevice();
    bool CreateSamplerStates();
    bool CreateShaders();

    // Prepares the intermediate texture for the source size and format.
    // No-op when nothing changed; creating textures per frame is expensive.
    bool EnsureSourceTexture(RenderTarget& rt, const D3D11_TEXTURE2D_DESC& srcDesc);

    Microsoft::WRL::ComPtr<ID3D11Device1>        m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext1> m_context;
    Microsoft::WRL::ComPtr<IDXGIFactory2>        m_dxgiFactory;
    D3D_FEATURE_LEVEL                            m_featureLevel = D3D_FEATURE_LEVEL_11_0;

    Microsoft::WRL::ComPtr<ID3D11SamplerState>   m_samplerLinear;

    // Point, not linear: a magnified pointer reads better with crisp edges.
    Microsoft::WRL::ComPtr<ID3D11SamplerState>    m_samplerPoint;
    Microsoft::WRL::ComPtr<ID3D11BlendState>      m_alphaBlend;
    Microsoft::WRL::ComPtr<ID3D11BlendState>      m_invertBlend;
    Microsoft::WRL::ComPtr<ID3D11VertexShader>    m_spriteVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader>     m_spritePS;
    Microsoft::WRL::ComPtr<ID3D11Buffer>          m_spriteBuffer;

    // No vertex buffer and no input layout: the vertex shader derives its
    // positions from SV_VertexID.
    Microsoft::WRL::ComPtr<ID3D11VertexShader>    m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader>     m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11Buffer>          m_uvBuffer;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> m_rasterNoCull;

    std::vector<RenderTarget> m_renderTargets;

    // PlanDirtyCopy's output, reused so a partial copy does not put the render
    // thread on the heap at display rate.
    std::vector<D3D11_BOX> m_copyBoxes;

#ifdef _DEBUG
    Microsoft::WRL::ComPtr<ID3D11Debug> m_debug;
#endif
};

} // namespace BetterMagnifier

#endif // BETTER_MAGNIFIER_D3D_RENDERER_H
