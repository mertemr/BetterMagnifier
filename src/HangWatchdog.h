#pragma once

// Notices a render thread that has stopped.
//
// The overlay is fullscreen, topmost and opaque, and the real pointer is hidden
// under it. If the thread that draws it wedges, the user is left behind a still
// picture of their own desktop with no pointer. Everything needed to get out of
// that has to come from a thread that is not the wedged one.
//
// The cost on the render thread is one relaxed store per tick. The watching is
// done by a thread that sleeps, four wakeups a second.

#ifndef BETTER_MAGNIFIER_HANG_WATCHDOG_H
#define BETTER_MAGNIFIER_HANG_WATCHDOG_H

#include <windows.h>
#include <atomic>
#include <functional>
#include <thread>

namespace BetterMagnifier {

// Long enough that a GPU hitch or a display change does not count, short enough
// that nobody reaches for the power button.
inline constexpr ULONGLONG kHangMs = 2000;

// Pure, for the self-check. beat is the time of the last tick, 0 when nothing is
// magnified. tripped is the beat a trip was last raised for: one hang, one trip.
bool HangExpired(ULONGLONG beat, ULONGLONG now, ULONGLONG tripped);

class HangWatchdog
{
public:
    HangWatchdog() = default;
    ~HangWatchdog() { Stop(); }

    HangWatchdog(const HangWatchdog&) = delete;
    HangWatchdog& operator=(const HangWatchdog&) = delete;

    // onHang runs on the watchdog's own thread while the render thread is stuck.
    // It must not wait on that thread, take a lock it may hold, or touch
    // anything it owns that is not atomic.
    void Start(std::function<void()> onHang);
    void Stop();

    // Render thread, every tick. False while there is nothing on screen to be
    // stuck behind.
    void Beat(bool magnifying)
    {
        m_beat.store(magnifying ? GetTickCount64() : 0, std::memory_order_relaxed);
    }

    // Render thread: did onHang run since the last call? Set only after onHang
    // has returned, so whatever it changed can safely be put back.
    bool ConsumeTrip() { return m_tripped.exchange(false, std::memory_order_acquire); }

private:
    void Watch();

    std::function<void()>  m_onHang;
    std::thread            m_thread;
    HANDLE                 m_stop = nullptr;
    std::atomic<ULONGLONG> m_beat{0};
    std::atomic<bool>      m_tripped{false};
};

#ifdef _DEBUG
void HangWatchdogSelfCheck();
#endif

} // namespace BetterMagnifier

#endif // BETTER_MAGNIFIER_HANG_WATCHDOG_H
