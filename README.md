<div align="center">

<img src="docs/images/logo.png" alt="BetterMagnifier icon" width="120">

# BetterMagnifier

[![Build](https://github.com/mertemr/BetterMagnifier/actions/workflows/build.yml/badge.svg)](https://github.com/mertemr/BetterMagnifier/actions/workflows/build.yml)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](LICENSE)
[![Latest release](https://img.shields.io/github/v/release/mertemr/BetterMagnifier?include_prereleases)](../../releases/latest)

</div>

A live screen magnifier for Windows 11/10 with the one thing the built-in
Windows Magnifier cannot do: **an independent zoom level per monitor.**

Toggle magnification on one display while the rest stay untouched, each at
its own zoom, with a composited pointer, edge-push panning, and an on-screen
readout — all driven by hotkeys or a control panel.

> Actively developed, pre-1.0. Core magnification, per-monitor zoom, edge-push
> panning and the control panel all work; a few interactive paths in the panel
> haven't been exercised by hand yet. See
> [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md#known-limitations) for the
> honest list.

## Features

- **Per-monitor zoom.** Each display has its own on/off state and zoom level;
  magnifying one does not touch the others.
- **Edge-push panning by default.** The view holds still while the pointer
  moves inside it and scrolls only once the pointer reaches a band near the
  edge — far calmer to read than a view that tracks every mouse twitch.
  Classic pointer-centred panning is available too.
- **A magnified, composited cursor**, scaled and positioned so clicks land
  where the sprite appears to point — not where the real, tiny cursor
  actually is.
- **On-screen readout.** A brief `2.50x` / `Frozen` indicator appears at the
  bottom of the screen when the zoom level or freeze state changes.
- **Freeze.** Pin the magnified view in place while the pointer keeps moving
  freely underneath it.
- **Hotkeys**, rebindable from the panel by pressing the combination you
  want — no typing, no format to get wrong:
  - `Ctrl+Alt+Z` — toggle zoom on the monitor under the pointer
  - `Ctrl+Alt+X` — freeze / unfreeze
  - `Win+Plus` / `Win+Minus` — step zoom in / out (optionally takes over the
    Windows Magnifier's own shortcuts)
  - `Ctrl+Alt+Mouse wheel` — step zoom in / out
  - `Win+middle-click` — freeze
  - `Ctrl+Alt+Shift+Q` — panic exit, always works even if the render thread
    has wedged
- **A control panel** (tray icon → Settings) with a live card per monitor,
  zoom limits, pointer tuning, follow mode, and a *Reload from disk* button
  for hand-editing `settings.ini`.
- **Survives locking the workstation.** Capture and input hooks both recover
  automatically after unlock.

## Screenshots

<img src="docs/images/control-panel.png" alt="BetterMagnifier control panel showing per-monitor zoom cards, hotkey capture, follow mode and zoom limits" width="640">

The control panel: one live card per monitor, hotkeys captured by pressing
them, follow mode, and zoom limits.

## Requirements

- Windows 10 or 11, 64-bit
- A GPU with a Direct3D 11 driver
- Administrator rights — see [why](docs/ARCHITECTURE.md#known-limitations) in
  the architecture doc; the short version is that low-level input hooks need
  the elevation to reliably see input from other elevated windows

## Install

Download **`BetterMagnifier-<version>-x64-setup.exe`** from
[Releases](../../releases/latest) and run it. It installs to
`C:\Program Files\BetterMagnifier`, adds a Start Menu shortcut, and brings the
Windows App Runtime with it, so a machine that has never run a WinUI
application works out of the box.

> **Windows will warn you.** These builds are not code-signed, so SmartScreen
> shows *"Windows protected your PC"*. Choose **More info → Run anyway**. If you
> would rather verify than trust, check your download against the
> `SHA256SUMS.txt` published with each release.

Windows also asks for administrator approval on every launch. That is the
manifest rather than a bug — see [Requirements](#requirements).

**Portable ZIP.** There is one, for people who would rather not install
anything, with two caveats stated in the archive: it needs the
[Windows App Runtime](https://aka.ms/windowsappsdk/1.8/latest/windowsappruntimeinstall-x64.exe)
installed separately, and it does not update itself.

### Using it

- **Toggle zoom:** `Ctrl+Alt+Z`, or the tray icon
- **Settings:** right-click the tray icon → Settings
- **Quit:** tray icon → Exit, or `Ctrl+Alt+Shift+Q` if something has gone wrong

Settings live at `%APPDATA%\BetterMagnifier\settings.ini`, and an uninstall
leaves them alone unless you tick the box that says otherwise.

### Updates

The installed copy checks GitHub for a newer release once a day and tells you
through a tray notification when it finds one. Nothing is downloaded or
installed until you press the button in **Settings → Updates**, and the whole
thing can be switched off there.

What it downloads is checked against the SHA-256 published with the release
before it is run. Note the limit of that: the digest and the installer come from
the same place, so it protects against a corrupted or truncated download rather
than against a compromised release. Authenticode signing is wired up and waiting
for a certificate.

## Code signing policy

**Releases are not signed yet.** The project is applying to the SignPath
Foundation. Once it is accepted, this applies to every signed release:

> Free code signing provided by [SignPath.io](https://about.signpath.io),
> certificate by [SignPath Foundation](https://signpath.org)

- **What gets signed:** only `BetterMagnifier.exe` and the setup, both built from
  this repository by [GitHub Actions](../../actions) on GitHub-hosted runners.
  The Microsoft components inside the setup keep Microsoft's own signatures.
- **Committer, reviewer and approver:** [mertemr](https://github.com/mertemr).
  Changes from anyone else are reviewed before they are merged, and every signing
  request is approved by hand.

### Privacy

BetterMagnifier has no telemetry and collects no user data. The screen is
captured only to draw the magnified view; it is never stored and never leaves
your computer.

This program will not transfer any information to other networked systems unless
specifically requested by the user or the person installing or operating it,
with one exception: the [update check](#updates). At most once a day it asks the
GitHub API for the latest release, which tells GitHub your IP address and the
BetterMagnifier version you run. It is on by default and can be switched off in
**Settings → Updates**. GitHub's
[privacy statement](https://docs.github.com/site-policy/privacy-policies/github-general-privacy-statement)
covers that request.

## Building from source

Requires Visual Studio 2022 (or newer) with the **Desktop development with
C++** workload and a recent Windows SDK. The control panel pulls in the
Windows App SDK via NuGet, so an internet connection is needed for the first
build.

```powershell
git clone https://github.com/mertemr/BetterMagnifier.git
cd BetterMagnifier
.\bm.ps1 run     # builds Debug x64 and launches it
```

`bm.ps1` wraps MSBuild so you don't need a Developer PowerShell:

```
.\bm.ps1            # build Debug
.\bm.ps1 run        # build Debug, then launch
.\bm.ps1 release    # build Release
.\bm.ps1 check      # build Debug + run the diagnostic modes (elevates once)
.\bm.ps1 errors     # WARN/ERROR lines from the newest log
.\bm.ps1 log        # show the newest log file
.\bm.ps1 kill       # kill running instances
.\bm.ps1 clean      # delete bin and obj
```

`TreatWarningAsError` is on for both configurations — a build is either clean
or it fails.

## How it's built

Three threads (render, input, GUI), no shared mutable state on the hot path,
D3D11 + Desktop Duplication for capture, and a from-scratch magnification
transform that keeps the composited cursor and click alignment consistent
under panning and zoom changes.

The full design — why it needs three threads, why the cursor is drawn by the
app instead of the OS, why administrator rights are required, and what
doesn't work yet — is in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Contributing

Issues and pull requests are welcome. If you're touching `src/`, read
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) first — most of the constraints
in this codebase (why hooks live on their own thread, why the panel has no
text boxes, why elevation is required) look arbitrary until you know the
reason, and the reason is usually a crash or a subtle bug that already
happened once.

## License

[Apache License 2.0](LICENSE).
