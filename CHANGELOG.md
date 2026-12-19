# Changelog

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
