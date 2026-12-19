# Lesen pihak ketiga / Third-party licences

Tilde Switcher is distributed under **GPL-3.0-or-later**. It links to or
bundles the following components (white paper 4.1: every release documents its
third-party components).

| Component | Version (build) | Licence | How it is used |
|---|---|---|---|
| Qt 6 (Core, Gui, Qml, Quick, QuickControls2, Sql) | 6.4+ | LGPL-3.0 | Dynamically linked |
| GStreamer core + plugins-base/good/bad | 1.20+ | LGPL-2.1+ | Dynamically linked / runtime plugins |
| gst-libav (FFmpeg) | 1.20+ | LGPL-2.1+ (FFmpeg built LGPL) | AAC encode, decoding of media files |
| OpenH264 (Cisco) | system | BSD-2-Clause (binary from Cisco licenses H.264 patents) | Default software H.264 encoder |
| x264 (gst-plugins-ugly) | optional | GPL-2.0+ | **Disabled by default**; enabled only with `-DVAS_ALLOW_GPL_ENCODERS=ON` |
| SQLite | system / Qt plugin | Public domain | Settings database |
| Barlow / Barlow Condensed fonts | 5.x (fontsource) | SIL OFL 1.1 (`resources/fonts/OFL-1.1.txt`) | Bundled UI font |
| AkVirtualCamera (webcamoid) | latest release at build time (`vcam\VERSION.txt`) | GPL-3.0 | **Windows only.** Its unmodified installer is shipped in `vcam\akvirtualcamera-setup.exe` and run only after the user agrees; the app talks to it through `AkVCamManager.exe` (separate program). Source: https://github.com/webcamoid/akvirtualcamera |
| NDI SDK | not included | Proprietary | Not shipped. NDI inputs require the user to install the NDI runtime and a GStreamer NDI plugin |

H.264/AAC: hardware encoders (NVENC, Quick Sync, VA-API, AMF, Media Foundation)
are used when present. Distributors are responsible for codec patent licensing
in their territory.

Tilde Switcher (named "Virtual ATEM Studio" up to version 1.2) is an independent
project. It is not affiliated with or endorsed by Blackmagic Design. ATEM and
other product names mentioned in the documentation belong to their owners.
The Tilde Switcher name and twin-tilde logo are part of this project (GPL-3.0-or-later).
