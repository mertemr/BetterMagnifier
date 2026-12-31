# Changelog

## [0.4.3](https://github.com/mertemr/BetterMagnifier/compare/v0.4.2...v0.4.3) (2026-12-31)


### Bug fixes

* **startup:** lift the limits on the logon task ([c0a1b85](https://github.com/mertemr/BetterMagnifier/commit/c0a1b859070d9d3b2b6de1581cdd26fe7a5fa94f))
* **startup:** lift the limits on the logon task ([64b4531](https://github.com/mertemr/BetterMagnifier/commit/64b4531a15d9fe7774946a58632ed7b8623f4ba2))


### Documentation

* add a code signing policy and privacy note ([7071d9f](https://github.com/mertemr/BetterMagnifier/commit/7071d9f2ad86454f48239950771b10c25178eaa5))
* add a code signing policy and privacy note ([1724817](https://github.com/mertemr/BetterMagnifier/commit/1724817c5d74a79bf1fe85ecd38ff912d590e7b1))

## [0.4.2](https://github.com/mertemr/BetterMagnifier/compare/v0.4.1...v0.4.2) (2026-12-31)


### Bug fixes

* **cursor:** invert the pixels that ask for it ([c2f6f85](https://github.com/mertemr/BetterMagnifier/commit/c2f6f85193b0cb623e23a14c7ccbaf90d17ab297))
* **input:** move the cursor with injected input ([f327994](https://github.com/mertemr/BetterMagnifier/commit/f327994d7ed590d18e7f522ea31a691be7ea63fe))
* **log:** cap the log folder and quiet releases ([72b412e](https://github.com/mertemr/BetterMagnifier/commit/72b412e60f0b95988175ec22baeff94103361cc3))
* **pointer:** keep the pointer in sight when frozen ([8388415](https://github.com/mertemr/BetterMagnifier/commit/8388415e0994d68c45f35a5449d4f74ebbcf8a14))
* **render:** keep drawing when capture stops ([d590230](https://github.com/mertemr/BetterMagnifier/commit/d590230fb7d4bed2b34b76a9ebbe95e42c89d4ae))
* selection, cursor, freeze and hang fixes while zoomed ([4a0591b](https://github.com/mertemr/BetterMagnifier/commit/4a0591b9df49ae7f8048a8b5272b40ea388590cf))
* **tray:** magnify our own context menu ([af0d61b](https://github.com/mertemr/BetterMagnifier/commit/af0d61b7a4323e6a6532268a2ba9f49262927cde))


### Build

* add an opt-in UIAccess variant ([bcc08a4](https://github.com/mertemr/BetterMagnifier/commit/bcc08a4e88971f5b64d1e8c69d65075a0818837b))
* **deps:** bump actions/upload-artifact ([39c901b](https://github.com/mertemr/BetterMagnifier/commit/39c901bb9728ab6a6d9fc106818130228def013c))
* **deps:** bump actions/upload-artifact from 7.0.1 to 7.0.2 in /.github/workflows in the github-actions group ([94a5b97](https://github.com/mertemr/BetterMagnifier/commit/94a5b9701c544e110545fa4def337cc11ebcc062))

## [0.4.1](https://github.com/mertemr/BetterMagnifier/compare/v0.4.0...v0.4.1) (2026-09-30)


### Bug fixes

* **overlay:** keep the taskbar topmost while zoomed ([cf00f47](https://github.com/mertemr/BetterMagnifier/commit/cf00f475b8470980bee85b98400167ebe5e65612))
* **overlay:** keep the taskbar topmost while zoomed ([b5e9252](https://github.com/mertemr/BetterMagnifier/commit/b5e9252c31558480b5b2acbcc9d41b217246a614))


### Performance

* **render:** pace the loop, release idle captures, copy only dirty regions ([3ce87cf](https://github.com/mertemr/BetterMagnifier/commit/3ce87cfa5590e88563f099528a8797348d7c0ffa))
* **render:** pace the loop, skip the frames nothing can see ([396f893](https://github.com/mertemr/BetterMagnifier/commit/396f893ae053f0cac50a8462fab5598f00ba1709))
* **render:** release idle captures, hold frames, copy only dirty regions ([d820eed](https://github.com/mertemr/BetterMagnifier/commit/d820eed6f636ea894a0f058cdadaa34bb589d407))


### Refactoring

* trim stale, redundant and untranslated comments ([b36886f](https://github.com/mertemr/BetterMagnifier/commit/b36886fbefd193e65983f9788b110fddeadcd39f))
* trim stale, redundant and untranslated comments ([bcaa0dd](https://github.com/mertemr/BetterMagnifier/commit/bcaa0dd7e9193b8dc7671cf9e8894e79e197ce8c))


### Documentation

* describe capture suspend, frame holding and dirty-region copy ([b7e24cd](https://github.com/mertemr/BetterMagnifier/commit/b7e24cdc3b1f59c2dac57e95732823fb05864644))

## [0.4.0](https://github.com/mertemr/BetterMagnifier/compare/v0.3.1...v0.4.0) (2026-08-28)


### Features

* logon-task startup, OSD fade, pointer and render fixes ([0d4e2a0](https://github.com/mertemr/BetterMagnifier/commit/0d4e2a0d67e5869e7cabc4f7175455f94011f46a))
* **osd:** shrink the readout and fade it out ([722634c](https://github.com/mertemr/BetterMagnifier/commit/722634c9efd0053e77727a5493dea0082cc5be45))


### Bug fixes

* **input:** widen echo buffer and dedupe repeat SetCursorPos targets ([c217044](https://github.com/mertemr/BetterMagnifier/commit/c217044de48e7a33c6b9ff1eb5e89dccb5e7e171))
* **osd:** fade the frozen readout, say Off, and stop the disabled flicker ([6fe41d5](https://github.com/mertemr/BetterMagnifier/commit/6fe41d55704be21c3c4040072a0d2e68ec867ca6))
* **render:** bind the sprite constant buffer to the pixel shader ([8d6f350](https://github.com/mertemr/BetterMagnifier/commit/8d6f350c1b67551609de80b46279f45ec809ee08))
* **startup:** register a logon task and boot at 1.00x ([ab16431](https://github.com/mertemr/BetterMagnifier/commit/ab164313ce70324cd992386daaf3727051955fb0))


### Documentation

* **architecture:** record the readout's fade, Off state and 1:1 inactive render ([aff314a](https://github.com/mertemr/BetterMagnifier/commit/aff314a36cb5bed8e1150b20fa74dbb4308d8790))

## [0.3.1](https://github.com/mertemr/BetterMagnifier/compare/v0.3.0...v0.3.1) (2026-08-17)


### Bug fixes

* **ci:** let the release workflow package an already-tagged release ([f7b6afc](https://github.com/mertemr/BetterMagnifier/commit/f7b6afcbe5e580da6048a16aac2dcf2f1a0b58a2))
* **ci:** let the release workflow package an already-tagged release ([bb37069](https://github.com/mertemr/BetterMagnifier/commit/bb370697bf6d9529a2d4bc625ece0a16c6290cb3))


### Documentation

* correct what the release workflow actually gates ([2ce991b](https://github.com/mertemr/BetterMagnifier/commit/2ce991b40f05f68815cf6a20b2b07e5b705382fa))

## [0.3.0](https://github.com/mertemr/BetterMagnifier/compare/v0.2.0...v0.3.0) (2026-08-17)


### Features

* **engine:** show a Disabled readout when Win+Plus is blocked ([141bdd5](https://github.com/mertemr/BetterMagnifier/commit/141bdd561b4ce85a2736c661e4085ba01249633a))


### Bug fixes

* **app:** focus existing window instead of second instance ([88eed6a](https://github.com/mertemr/BetterMagnifier/commit/88eed6a2cf8765f2460b76e67566dc410b57688a))
* **app:** focus existing window instead of second instance on taskbar click ([b2b450c](https://github.com/mertemr/BetterMagnifier/commit/b2b450cb7e142068d9386940d38a68e9add16ac7))
* **ci:** install the Windows App Runtime before the self-check ([a96d911](https://github.com/mertemr/BetterMagnifier/commit/a96d91153c588391e2af35cde2dd0a4e7269b2ed))
* **ci:** install the Windows App Runtime before the self-check ([57627f0](https://github.com/mertemr/BetterMagnifier/commit/57627f08b79559afda879ef6b6aff8540b26f9cb))
* **engine:** stop Win+Plus from re-enabling an explicitly disabled monitor ([b98088e](https://github.com/mertemr/BetterMagnifier/commit/b98088e8014c0560f30bd75913115f67d70bf09f))
* **engine:** Win+Plus no longer re-enables a disabled monitor ([14503d2](https://github.com/mertemr/BetterMagnifier/commit/14503d2ef705b62c4ed50b5a76521d6d2e8b9d9f))


### CI

* cache the NuGet packages and the runtime installer ([c19c0de](https://github.com/mertemr/BetterMagnifier/commit/c19c0defac64d133b362eab44ba131984003e59e))

## [0.2.0](https://github.com/mertemr/BetterMagnifier/compare/v0.1.1...v0.2.0) (2026-08-16)


### Features

* add auto update and versioning ([f435bbe](https://github.com/mertemr/BetterMagnifier/commit/f435bbeef6a518434e942f526d65b44f87c801cd))
* **installer:** per-machine NSIS setup with silent install support ([973cf44](https://github.com/mertemr/BetterMagnifier/commit/973cf447aa167880de3b3c9da3a1282c326fb9ce))
* **panel:** add the Updates card ([61a88c3](https://github.com/mertemr/BetterMagnifier/commit/61a88c38680721d82db2ff528a1f78df2b4d00a3))
* **settings:** persist the update check preference, cadence and skip ([c633f10](https://github.com/mertemr/BetterMagnifier/commit/c633f101b00350d0fc76a4781ed2c8b0fa5fab0d))
* **tray:** announce an available update and offer a manual check ([8bedb3e](https://github.com/mertemr/BetterMagnifier/commit/8bedb3e38cf317e176d9bc07c17f0928416c909c))
* **update:** add the update state channel between threads ([5fab5d2](https://github.com/mertemr/BetterMagnifier/commit/5fab5d21114288b33c5909809c041fd2e27a0854))
* **update:** download, verify by digest, and hand off to the installer ([99302b2](https://github.com/mertemr/BetterMagnifier/commit/99302b2dbdaba738ebc266e040f0708222369eef))
* **update:** fetch the release feed on a thread of its own ([a7a83d4](https://github.com/mertemr/BetterMagnifier/commit/a7a83d43ae8590168a68a0124aca15aa8b220b74))
* **update:** parse the release feed, compare versions, verify digests ([d18b476](https://github.com/mertemr/BetterMagnifier/commit/d18b476315e3282accdf1d615baee6849d53d919))
* **update:** run the startup check and route update actions ([7e51a5d](https://github.com/mertemr/BetterMagnifier/commit/7e51a5d6659e9c6a3783fd12bafe3d3891225d93))


### Bug fixes

* **ci:** bound the self-check and print its log when it does not pass ([a32b133](https://github.com/mertemr/BetterMagnifier/commit/a32b133ffa871b33651b99da97924e1008a057d7))
* **ci:** wait for the self-check process before reading its exit code ([0c98bc6](https://github.com/mertemr/BetterMagnifier/commit/0c98bc60643f4c1e97244f64dbb6d28f2ba78fd2))


### Refactoring

* give the version a single source in src/Version.h ([a19034c](https://github.com/mertemr/BetterMagnifier/commit/a19034c833d34df5d366b1cdc19145b4e36e98ee))


### Documentation

* cover packaging, releases and the update path ([83330e8](https://github.com/mertemr/BetterMagnifier/commit/83330e8957e1368f22c4c7fd6ac6513f1d6c7698))


### CI

* build gate on PRs, release-please and packaging on main ([bd51f5d](https://github.com/mertemr/BetterMagnifier/commit/bd51f5dc4ecd4cdfb249363537db0685b33c5730))
