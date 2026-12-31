#include "pch.h"
#include "HangWatchdog.h"
#include "Logger.h"

namespace BetterMagnifier {

namespace {
constexpr DWORD kPollMs = 250;
} // namespace

bool HangExpired(ULONGLONG beat, ULONGLONG now, ULONGLONG tripped)
{
    return beat != 0 && beat != tripped && now > beat && now - beat >= kHangMs;
}

void HangWatchdog::Start(std::function<void()> onHang)
{
    if (m_thread.joinable())
        return;

    m_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!m_stop)
    {
        LOG_WARN("Hang watchdog could not start: {}", GetLastError());
        return;
    }

    m_onHang = std::move(onHang);
    m_thread = std::thread([this] { Watch(); });
}

void HangWatchdog::Stop()
{
    if (m_thread.joinable())
    {
        SetEvent(m_stop);
        m_thread.join();
    }

    if (m_stop)
    {
        CloseHandle(m_stop);
        m_stop = nullptr;
    }
}

void HangWatchdog::Watch()
{
    ULONGLONG tripped = 0;

    while (WaitForSingleObject(m_stop, kPollMs) == WAIT_TIMEOUT)
    {
        const ULONGLONG beat = m_beat.load(std::memory_order_relaxed);
        if (!HangExpired(beat, GetTickCount64(), tripped))
            continue;

        tripped = beat;

        // Act first, log after: the logger's mutex may be held by the very
        // thread that is stuck.
        m_onHang();
        m_tripped.store(true, std::memory_order_release);

        LOG_ERROR("Render thread has not ticked for {} ms, magnified view taken down",
                  GetTickCount64() - beat);
    }
}

#ifdef _DEBUG
void HangWatchdogSelfCheck()
{
    BM_SELFCHECK(!HangExpired(0, 100000, 0));                      // nothing magnified
    BM_SELFCHECK(!HangExpired(5000, 5000 + kHangMs - 1, 0));       // merely slow
    BM_SELFCHECK(HangExpired(5000, 5000 + kHangMs, 0));            // stuck
    BM_SELFCHECK(!HangExpired(5000, 5000 + kHangMs * 9, 5000));    // same hang, already raised
    BM_SELFCHECK(HangExpired(9000, 9000 + kHangMs, 5000));         // a second one
    BM_SELFCHECK(!HangExpired(5000, 4990, 0));                     // beat landed mid-check

    LOG_INFO("HangWatchdogSelfCheck passed");
}
#endif

} // namespace BetterMagnifier
