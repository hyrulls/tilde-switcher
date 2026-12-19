# Changelog

## 1.3.0 — 2026-12-20 (new name: Tilde Switcher)

### Changed
- **Virtual ATEM Studio is now Tilde Switcher.** New name everywhere: window, installers
  (`TildeSwitcher-Setup-x64.msi/.exe`, `tilde-switcher_1.3.0_amd64.deb`, `TildeSwitcher-x86_64.AppImage`),
  program `tilde-switcher`, Start menu / app menu entry, user guide and the Windows virtual camera
  (now "Tilde Switcher").
- **New logo:** twin tilde (≈) in red, green and blue. Used for the app icon, the title bar, the default
  logo bug (DSK 1), the animated MP1 slate and the virtual camera's idle picture.
- Settings are copied automatically from the old `VirtualATEMStudio` folder the first time Tilde Switcher
  starts (the old folder is left in place). New recordings go to `Videos/TildeSwitcher`.
- Upgrades in place: the Windows installers keep the same upgrade code, so they replace Virtual ATEM Studio;
  the DEB package replaces `virtual-atem-studio`.
- Repository: https://github.com/hyrulls/tilde-switcher (the old URL redirects).

## 1.2.0 — 2026-12-20 (SuperSource + Windows virtual camera)

### Added
- **SuperSource (SSRC)** — a new source that places up to six inputs in one frame: layouts 2-up, 2×2, 3×2 (six cameras)
  and 1+5 (one large speaker over five). Each box can hold CAM1–CAM6, MP1 or BARS, or be left empty.
  - Name labels on every box (from Inputs), and an optional **active speaker highlight**: the box whose linked audio
    channel is above −32 dBFS gets a yellow border (700 ms hold so it does not flicker).
  - SSRC is a full bus source (key `9` = Preview, `Shift+9` = Program), so it goes to Program, recording, streaming and
    the virtual camera like any camera; tally lights every camera shown inside it.
  - SSRC tile in the Multiview; new SuperSource panel; macros `ssrcLayout`, `ssrcBox`, `ssrcLabels`, `ssrcHighlight`;
    two built-in macros "Panel SuperSource 2×2" and "Grid 6 Kamera 3×2" (8 built-in macros now).
  - Audio channels gain a **Camera link** setting (MIC1–3 → CAM1–3 by default) used for the speaker highlight.
  - Layout, boxes and options are saved with the session.
- **Virtual camera on Windows 11** through the AkVirtualCamera DirectShow driver (GPL-3.0). The Windows installers
  carry the driver installer; the first time Virtual Camera is switched on the app asks for consent, installs it with
  one UAC prompt and creates the camera "Virtual ATEM Studio" (1280×720, up to 30 fps) for Google Meet, Zoom, Teams and OBS.
  A "Flip V-Cam" toggle corrects apps that show the picture upside down.
- Tests: `tst_supersource` (layout geometry, rendering, speaker border, validation) and `tst_vcam` (AkVirtualCamera
  command line, settings file and raw frame stream against a stand-in manager).
- `--selftest-ssrc <layout>` and `--selftest-vcam` command-line options.

### Changed
- Compositor renders SuperSource once per frame and reuses it for Program, Preview, Multiview and outputs (about 4–6 ms
  per 1080p frame on a 2-core CPU).
- User guide: new sections "SuperSource (SSRC)" and "Google Meet & kamera maya" (BM/EN), 15 sections.

## 1.1.0 — 2026-12-19 (first native build)

First native implementation of the *Virtual ATEM Studio* white paper v1.1.

### Added
- C++20 / Qt 6 / QML application with GStreamer media engine (Windows 11 and Linux Mint targets).
- Switcher M/E: Preview/Program, CAM1–CAM6, MP1, BARS, BLK; CUT, AUTO, MIX, DIP, WIPE (4 patterns), STINGER, FADE;
  T-Bar; FTB; SWAP; custom durations 40–10000 ms.
- Upstream keyer (chroma/luma, spill suppression), PIP, DSK logo (custom PNG), DSK lower third; Clean Feed.
- Multiview with tally; "NO SIGNAL" slate and automatic reconnect of failed inputs.
- Inputs: test patterns, V4L2 / Media Foundation cameras and capture cards (GstDeviceMonitor), video files (looping), still images.
- 8-channel audio mixer: gain, 3-band EQ, compressor, noise gate, delay, fader, mute, solo/PFL monitor, ON/AFV/OFF,
  Independent Audio, master limiter (−1 dBFS), real meters from GStreamer `level`.
- Program recording (H.264 + AAC, MKV/MP4) with safe EOS finalisation; optional ISO recording of every input.
- RTMP / RTMPS / SRT streaming; virtual camera on Linux (v4l2loopback).
- Automatic hardware encoder selection (NVENC, Quick Sync, VA-API, AMF, Media Foundation) with OpenH264 fallback.
- Hardware detection + Basic/Standard/Professional profiles; system monitor with operator-approved adaptive actions.
- JSON macro engine with 6 built-in macros and user macros.
- SQLite configuration in the user data folder; settings survive upgrades and uninstall.
- Bilingual UI (Bahasa Melayu / English), Dark / Light theme, guided tour, searchable user guide, keyboard shortcuts.
- Packaging: DEB (CPack), AppImage (linuxdeploy), MSI + EXE bootstrapper (WiX v5), SHA-256 manifest, CI pipeline.

### Known limitations
- Compositor uses the CPU (QPainter) backend. 1080p30 with 4 inputs is comfortable on a modern 4-core CPU;
  6 × 1080p60 needs the planned OpenGL backend (white paper 4.1).
- No NDI input (proprietary SDK not bundled), no PTZ control, one upstream keyer, no AUX outputs yet.
- Windows virtual camera needs a separate DirectShow/Media Foundation driver (not included).
- Changing an audio channel's source rebuilds the audio graph (≈0.5 s dropout).
