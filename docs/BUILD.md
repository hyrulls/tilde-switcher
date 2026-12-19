# Membina & mengedar / Build & release

All four official packages are built from the same commit and version (white paper 11.5).

## Linux (Ubuntu 24.04 = Linux Mint 22 baseline)

```bash
scripts/build-linux.sh                 # Release build → ctest → headless self-test with recording → DEB → AppImage → SHA256SUMS
SKIP_APPIMAGE=1 scripts/build-linux.sh # skip AppImage (no network / no FUSE)
```

| Step | Tool | Output |
|---|---|---|
| Configure / build | CMake ≥ 3.21 + Ninja, GCC 13 (C++20) | `build-release/virtual-atem-studio` |
| Unit tests | QtTest + CTest | switcher, compositor, config, macro, audio maths |
| Smoke test | `--selftest 7 --selftest-record` | `dist/selftest.json` + an MKV in `~/Videos/VirtualATEMStudio` |
| DEB | CPack (`cmake/Packaging.cmake`), `dpkg-shlibdeps` | `virtual-atem-studio_1.2.0_amd64.deb` |
| AppImage | linuxdeploy + qt + gstreamer plugins | `VirtualATEMStudio-x86_64.AppImage` |
| Checksums | `scripts/release-manifest.sh` | `SHA256SUMS`, `release-manifest.json` |

DEB dependencies are computed by `dpkg-shlibdeps` (so `t64` library names on 24.04 are correct) plus the runtime QML
and GStreamer plugin packages listed in `cmake/Packaging.cmake`. Build the DEB on the oldest distribution you
support; a DEB built on 24.04 targets Linux Mint 22 / Ubuntu 24.04 and newer.

## Windows 11

Prerequisites: Visual Studio 2022 Build Tools, CMake, Ninja, Qt 6.5+ (msvc2019_64), GStreamer 1.24.13 MSVC x86_64
runtime **and** development installers, WiX Toolset v5 (`dotnet tool install --global wix`).

```powershell
$env:QT_ROOT = "C:\Qt\6.7.3\msvc2019_64"
$env:GSTREAMER_1_0_ROOT_MSVC_X86_64 = "C:\gstreamer\1.0\msvc_x86_64\"
scripts\build-windows.ps1
```

The script stages the app with `windeployqt`, copies the GStreamer runtime and only the plugins the app uses
into `lib\gstreamer-1.0`, and builds:

- `VirtualATEMStudio-Setup-x64.msi` — Windows Installer, per-machine or per-user (`packaging/windows/msi/Package.wxs`)
- `VirtualATEMStudio-Setup-x64.exe` — WiX Burn bootstrapper with OS check and VC++ runtime (`packaging/windows/exe/Bundle.wxs`)

At start-up the app points GStreamer at the bundled `lib\gstreamer-1.0` folder (see `useBundledGStreamer()` in `src/main.cpp`).

### Code signing

Set `VAS_SIGN_PFX` (path to a PFX provided by your CI secret store) and `VAS_SIGN_PASSWORD`. Binaries, MSI and EXE
are signed with SHA-256 and an RFC 3161 timestamp. **Never commit the private key** (`.gitignore` blocks `*.pfx`).

## CI

`.github/workflows/release.yml` builds Linux and Windows on every push, runs the tests, installs and removes the
DEB, and on a `v*` tag publishes MSI, EXE, AppImage, DEB, `SHA256SUMS` and `release-manifest.json`.

## Build options

| Option | Default | Effect |
|---|---|---|
| `VAS_BUILD_TESTS` | ON | Unit tests |
| `VAS_ALLOW_GPL_ENCODERS` | OFF | Lets the app use x264. Changes the licence obligations of the binary distribution |
