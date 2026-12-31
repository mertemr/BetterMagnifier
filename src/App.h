#pragma once

// Application orchestrator. Owns and sequences every component; does no real
// work itself.

#ifndef BETTER_MAGNIFIER_APP_H
#define BETTER_MAGNIFIER_APP_H

#include "MonitorManager.h"
#include "DXGICapture.h"
#include "D3DRenderer.h"
#include "OverlayWindow.h"
#include "HotkeyManager.h"
#include "TrayIcon.h"
#include "AppMessages.h"
#include "StatusSnapshot.h"
#include "SettingsStore.h"
#include "InputThread.h"
#include "ViewportController.h"
#include "ViewportSnapshot.h"
#include "CursorRenderer.h"
#include "OsdRenderer.h"
#include "ControlPanel.h"
#include "UpdateChecker.h"
#include "FramePacer.h"
#include "HangWatchdog.h"

#include <windows.h>
#include <vector>
#include <array>
#include <chrono>
#include <string>

namespace BetterMagnifier {

class App
{
public:
    App() = default;
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    bool Initialize(HINSTANCE hInstance);
    int  Run();
    void Shutdown();

    // Valid for as long as App lives.
    StatusSnapshot* Status()   { return &m_status; }
    SettingsStore*  Settings() { return &m_settings; }

private:
    bool CreateMessageWindow();
    bool InitializeComponents();
    void SetupCallbacks();

    // Fill the snapshot's static monitor fields (init and display change).
    void PublishMonitorInfo();

    // Rate-limited: EVENT_OBJECT_SHOW fires constantly and calling
    // SetWindowPos on every one of them is z-order noise.
    //
    // onlyIfCovered is the periodic backstop: it re-asserts only an overlay
    // that something visible is actually on top of. The event path passes
    // false and asserts unconditionally, as it always has.
    void AssertOverlaysTopmost(bool onlyIfCovered = false);

    // idle false skips the wait at the end, for a caller that is not Run: the
    // tray menu's modal loop has a pace of its own.
    void Update(bool idle = true);

    // Rebuild on a new device after the old one was removed. False while that is
    // not possible yet; the desktop is uncovered in the meantime.
    bool RecoverDevice();

    // Watchdog thread, while this one is stuck. Atomics and window handles only.
    void OnRenderHang();
    void RenderMonitor(size_t monitorIndex);

    // Push the settings' frame-rate ceiling into every monitor's pacer.
    // Called from Initialize, ApplySettings and OnDisplayChange, because the
    // answer depends on both the setting and the monitor's refresh rate and
    // either can move without the other.
    void ApplyFrameRateCaps();

    // How long the loop may idle before the next monitor is due a frame.
    // Zero when something is due now.
    std::chrono::steady_clock::duration TimeUntilNextFrame(
        std::chrono::steady_clock::time_point now) const;

    // Above normal while any monitor is magnified, normal otherwise.
    // A magnifier that stutters under load is not doing its job, and the load
    // it competes with is usually the thing being magnified.
    void ApplyRenderThreadPriority(bool anyActive);

    // Act on whichever monitor holds the cursor.
    void OnToggleZoom();
    void OnFreeze();

    // Same, on a named monitor: the control panel drives one card at a time.
    void ToggleZoomOnMonitor(size_t monitorIndex);

    // rememberZoomLevel, off for a session the logon task started.
    bool RememberZoom() const;

    void OnShowPanel();

    // ── Updates ──

    // Raises the tray balloon on the transition into Available; the panel
    // polls the rest.
    void OnUpdateState(UpdateState state);

    // Check now / install / skip, from the panel or the tray menu.
    void OnUpdateAction(WPARAM action);

    // The 24-hour floor lives here rather than in UpdateChecker: it is a
    // settings question, and UpdateChecker owns no settings.
    void MaybeCheckForUpdates();

    // A binding came back from the input thread's keyboard hook.
    // packed = (which << 16) | virtual key; see WM_APP_HOTKEY_CAPTURED.
    void OnHotkeyCaptured(UINT modifiers, UINT packed);

    // Turns zoom ON when it is off and direction is positive; turns it OFF
    // when stepping down reaches minZoom.
    void OnZoomStep(int direction);

    void OnDisplayChange();
    void OnFocusChanged(HWND focused);
    void ApplySettings();

    // The live-tunable subset, called at startup as well as on change.
    // ApplySettings is only reachable from WM_APP_SETTINGS_CHANGED, so anything
    // that lives only there never takes effect until the user changes something.
    void ApplyPointerSettings();

    // Locking the workstation switches to the secure desktop, which tears down
    // our low-level hooks; Windows does not put them back. RegisterHotKey
    // bindings survive, the hooks do not, so Win+Plus and Ctrl+Alt+wheel go
    // dead until they are reinstalled.
    void OnSessionUnlock();

    // kFocusedMonitor resolves to whichever monitor holds the cursor.
    bool ResolveMonitorIndex(WPARAM wparam, size_t& outIndex) const;

    static LRESULT CALLBACK MessageWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HINSTANCE                   m_hInstance   = nullptr;
    HWND                        m_messageHwnd = nullptr;

    MonitorManager              m_monitorManager;
    D3DRenderer                 m_renderer;
    HotkeyManager               m_hotkeyManager;
    TrayIcon                    m_trayIcon;
    std::vector<DXGICapture>    m_captures;
    std::vector<OverlayWindow>  m_overlays;

    SettingsStore               m_settings;
    InputThread                 m_inputThread;
    StatusSnapshot              m_status;
    ControlPanel                m_controlPanel;
    UpdateChecker               m_updateChecker;

    // One balloon per version per run.
    std::wstring                m_announcedVersion;

    // The startup check is deferred to the first frame: a network call should
    // not be able to slow the application coming up.
    bool                        m_updateCheckStarted = false;

    // The source rectangle and the edge-push pan. Owned here for lifetime, but
    // mutated only on the input thread — see InputThread::Attach.
    ViewportController          m_viewport;
    ViewportSnapshot            m_viewportSnapshot;

    // Push monitor rects and the settled zoom to the input thread. Called every
    // frame; bumpLayout only on a topology change.
    void PublishViewportRequests(bool bumpLayout);

    // Turn pointer compositing on exactly while a monitor is magnified, and
    // only when the pointer can be hidden safely.
    // anyMonitorZoomed drives the one-shot Windows Magnifier clash check;
    // pointerOnMagnified is what the pointer feature itself follows.
    void UpdatePointerCompositing(bool anyMonitorZoomed, bool pointerOnMagnified);

    CursorCache m_cursorCache;
    bool        m_pointerCompositing = false;

    // ── On-screen readout ──
    //
    // One per monitor, because zoom is per monitor and a single shared readout
    // would have to lie about which display it was describing.
    struct OsdState
    {
        std::wstring text;
        std::chrono::steady_clock::time_point until{};

        // Outlives `until` instead of disappearing at it, drawn faded once the
        // full-strength window has passed. Freeze is the only user of this: it
        // is a state rather than an event and has to stay visible, but a solid
        // pill sitting over the content forever is its own problem.
        bool persistent = false;

        // Last observed engine state, so a change can be detected. Tracked even
        // while the monitor is idle: without that, turning zoom on would look
        // like "no change" whenever the level happened to match the last one.
        float lastZoom   = -1.0f;
        bool  lastFrozen = false;
        bool  lastActive = false;
        bool  seen       = false;   // suppresses a readout on the first frame
    };

    std::array<OsdState, StatusSnapshot::kMaxMonitors> m_osd{};
    OsdCache m_osdCache;

    // Note the state a monitor is in and raise a readout when it moved.
    void UpdateOsd(size_t monitorIndex, const MonitorInfo& mon);

    static constexpr std::chrono::milliseconds kOsdDuration{1400};

    // What a persistent readout settles at once kOsdDuration is up: still there
    // to be found, no longer competing with the content it sits on.
    static constexpr float kOsdFadedOpacity = 0.12f;

    // Tail of kOsdDuration spent fading rather than switching.
    static constexpr std::chrono::milliseconds kOsdFade{450};

    // Sprite size relative to the content scale. Cached rather than read from
    // SettingsStore in the draw call: the panel thread writes that struct and
    // only then posts WM_APP_SETTINGS_CHANGED, so a per-frame read would be
    // racing it. ApplyPointerSettings is the far side of that message.
    float m_cursorScale = 1.0f;

    // Latched once the sprite has proved it cannot be drawn. Without the latch
    // UpdatePointerCompositing would turn the feature straight back on next
    // frame and hide the pointer again, so the failure would loop instead of
    // stopping.
    bool m_pointerCompositingBroken = false;

    int m_spriteFailures = 0;
    static constexpr int kSpriteFailureLimit = 30;

    // Edge-triggers the Windows Magnifier clash check on the transition into
    // magnifying, rather than paying for a FindWindow every frame.
    bool m_wasZoomed = false;

    std::array<std::chrono::steady_clock::time_point, StatusSnapshot::kMaxMonitors> m_lastFrameTime{};

    // Last presented source region. If neither the screen nor the anchor
    // changed there is nothing new to show, and presenting anyway only burns
    // GPU time.
    std::array<RECT, StatusSnapshot::kMaxMonitors> m_lastSrcRect{};

    // The sprite is part of what is on screen, so it is part of "did anything
    // change". Without it, edge-push holding the source rect still — which is
    // the entire feature — froze the magnified pointer mid-move.
    std::array<POINT, StatusSnapshot::kMaxMonitors>       m_lastSpritePos{};
    std::array<const void*, StatusSnapshot::kMaxMonitors> m_lastSpriteShape{};

    // Same reasoning for the readout. Its position is fixed, so identity alone
    // is enough — and it has to be here, or the readout would appear on a still
    // screen and then never be cleared, because its expiry changes nothing else
    // the skip test can see.
    std::array<const void*, StatusSnapshot::kMaxMonitors> m_lastOsdShape{};
    std::array<int, StatusSnapshot::kMaxMonitors>        m_lastOsdAlpha{};

    // ── Frame pacing ──
    //
    // One pacer per monitor, because refresh rates differ. It replaces vSync,
    // which the layered overlay cannot have; see FramePacer.h.
    std::array<FramePacer, StatusSnapshot::kMaxMonitors> m_pacers{};

    FrameWaiter m_frameWaiter;

    // Set when a suspended capture is resumed: the next acquire on that
    // monitor may block briefly for the new session's first frame, because
    // until it arrives there is nothing at all to draw. See RenderMonitor.
    std::array<bool, StatusSnapshot::kMaxMonitors> m_awaitFirstFrame{};
    static constexpr UINT kFirstFrameTimeoutMs = 100;

    // ── Not leaving the user behind a dead picture ──
    HangWatchdog m_watchdog;

    // Overlays currently on screen, for the watchdog. m_overlays itself is off
    // limits to it: the vector is rebuilt on a display change.
    std::array<std::atomic<HWND>, StatusSnapshot::kMaxMonitors> m_visibleOverlays{};

    // End of the last tick with something magnified; default-constructed
    // otherwise. A gap in it is a stall, and worth a line in the log.
    std::chrono::steady_clock::time_point m_lastTick{};
    static constexpr std::chrono::milliseconds kStallWarning{500};

    std::chrono::steady_clock::time_point m_lastDeviceRecovery{};

    // A magnified monitor whose overlay is down because its capture has been
    // gone too long. The user is looking at the real desktop there.
    bool m_viewStale = false;

    // What the logon task was last set to, so that it is touched when that
    // setting changes and not for every tick of every slider.
    bool m_logonTaskEnabled = false;

    // Latched so SetThreadPriority is called on the transition rather than
    // every tick.
    bool m_renderPriorityRaised = false;

    // Nothing presented this tick means vSync did not pace the loop, so it
    // needs an explicit sleep.
    bool m_presentedThisTick = false;

    std::chrono::steady_clock::time_point m_lastTopmostAssert{};
    std::chrono::steady_clock::time_point m_lastCoverCheck{};

    bool m_running     = false;
    bool m_initialized = false;

    static App* s_instance;   // for the static WndProc

    static constexpr wchar_t kMsgWindowClass[] = L"BetterMagnifierMsg";
};

} // namespace BetterMagnifier

#endif // BETTER_MAGNIFIER_APP_H
