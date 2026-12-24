<p align="center"><img src="resources/icons/tilde-switcher.svg" width="128" alt="Tilde Switcher logo"></p>

# Tilde Switcher

**Switcher produksi video langsung berasaskan perisian** untuk Windows 11 dan Linux Mint. Ia dibina dalam C++20, Qt 6 / QML dan GStreamer, berdasarkan kertas putih projek v1.1 (projek ini dahulunya bernama *Virtual ATEM Studio*).

Tukar sehingga enam kamera antara Preview dan Program dengan transisi profesional, keyer, grafik, mixer audio lapan saluran, rakaman, penstriman dan kamera maya. Semuanya berjalan pada komputer biasa tanpa perkakasan switcher khusus.

> Projek bebas. Tidak bergabung dengan atau disokong oleh Blackmagic Design (rujuk `LICENSES/THIRD_PARTY.md`).

---

## Ciri utama

| Bahagian | Ciri |
|---|---|
| Switcher M/E | Preview/Program, CAM1–CAM6, MP1, BARS, BLK · CUT, AUTO, MIX, DIP, WIPE (4 corak), STINGER, FADE · T-Bar · FTB · SWAP · tempoh 40–10000 ms |
| Keyer & grafik | USK chroma/luma key dengan spill suppression · PIP · DSK logo (PNG sendiri) · DSK lower third · Clean Feed |
| Input | Kamera USB dan capture card (V4L2 / Media Foundation), fail video (berulang), imej pegun, corak ujian · penyambungan semula automatik |
| SuperSource | Sehingga 6 input dalam satu bingkai: 2-up, 2×2, 3×2, 1+5 · label nama · bingkai kuning pada penceramah aktif · terus ke Program, rakaman, strim dan kamera maya |
| Multiview | 6 kamera + MP1 + SuperSource + Clean Feed, dengan tally merah/hijau dan slate "TIADA SIGNAL" |
| Audio | 8 saluran logik: gain, EQ 3-jalur, compressor, noise gate, delay, fader, mute, solo (monitor PFL), ON/AFV/OFF, Independent Audio, limiter master −1 dBFS, meter sebenar |
| Output | Rakaman Program H.264 + AAC (MKV/MP4) yang ditutup dengan selamat · rakaman ISO setiap input · strim RTMP/RTMPS/SRT · kamera maya Windows 11 (AkVirtualCamera, dipasang automatik) dan Linux (v4l2loopback) — untuk Google Meet, Zoom, Teams |
| Adaptif | Pengesanan CPU/RAM/GPU/encoder · profil Basic / Standard / Professional · pemantau sistem sebenar · amaran tanpa mengubah Program secara senyap |
| Pengendali | BM / EN · Gelap / Terang · lawatan berpandu · panduan boleh dicari · pintasan papan kekunci · makro JSON |

## Pemasangan

| Platform | Fail | Cara |
|---|---|---|
| Linux Mint 22 / Ubuntu 24.04 | `tilde-switcher_1.3.1_amd64.deb` | `sudo apt install ./tilde-switcher_1.3.1_amd64.deb` |
| Linux lain (glibc 2.39+: Mint 22, Ubuntu 24.04+, Debian 13, Fedora 40+) | `TildeSwitcher-x86_64.AppImage` | `chmod +x TildeSwitcher-x86_64.AppImage && ./TildeSwitcher-x86_64.AppImage` |
| Windows 11 | `TildeSwitcher-Setup-x64.exe` (atau `.msi`) | Wizard pemasangan; turut memasang VC++ runtime jika perlu. Pemacu kamera maya dipasang kali pertama butang Virtual Camera ditekan |
| Windows 11 (IT / GPO) | `TildeSwitcher-Setup-x64.msi` | `msiexec /i TildeSwitcher-Setup-x64.msi` |

Semak integriti dengan `sha256sum -c SHA256SUMS` (Linux) atau `Get-FileHash` (Windows).

**Pemacu capture card tidak disertakan.** Pasang pemacu daripada pengeluar kad anda. Untuk kamera maya di Linux, jalankan:

```bash
sudo apt install v4l2loopback-dkms
sudo modprobe v4l2loopback exclusive_caps=1 card_label="Tilde Switcher"
```

## Mula pantas

1. Buka **Peranti**, kemudian tetapkan setiap slot CAM kepada kamera, capture card atau fail video.
2. Tekan **1–6** untuk menyediakan sumber dalam Preview.
3. Tekan **Space** untuk CUT atau **Enter** untuk AUTO. **L** menghidupkan lower third dan **R** memulakan rakaman.
4. Tekan **H** untuk membuka panduan lengkap, atau **Lawatan** untuk tur berpandu.

Panduan penuh terdapat dalam [`docs/PANDUAN_PENGGUNA.md`](docs/PANDUAN_PENGGUNA.md).

## Membina daripada sumber

```bash
# Linux Mint 22 / Ubuntu 24.04
sudo apt install cmake ninja-build g++ qt6-base-dev qt6-declarative-dev libgstreamer1.0-dev \
  libgstreamer-plugins-base1.0-dev gstreamer1.0-plugins-{base,good,bad} gstreamer1.0-libav gstreamer1.0-x \
  qml6-module-qtquick{,-controls,-layouts,-window,-dialogs,-templates} qml6-module-qtqml-{workerscript,models} \
  qml6-module-qt-labs-folderlistmodel qml6-module-qtcore libqt6sql6-sqlite
scripts/build-linux.sh          # kompil + ujian + ujian rakaman + DEB + AppImage + SHA256SUMS
```

```powershell
# Windows 11 (Qt 6.5+ MSVC, GStreamer 1.24 MSVC, WiX v5)
scripts\build-windows.ps1       # kompil + ujian + windeployqt + MSI + EXE + SHA256
```

Butiran lanjut ada dalam [`docs/BUILD.md`](docs/BUILD.md). Seni bina dan pemetaan modul kertas putih ada dalam [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Ujian kendiri tanpa skrin

```bash
QT_QPA_PLATFORM=offscreen tilde-switcher --profile basic --selftest 8 --selftest-record --screenshot shot.png
```

Arahan ini menjalankan switcher, transisi dan grafik, merakam Program selama 4 saat, kemudian mencetak FPS, masa render, encoder dan fail rakaman dalam format JSON.

## Status dan had yang diketahui

- **Kompositor CPU (QPainter).** Diuji pada 2 teras: 720p30 dengan 2 input pada ~30 fps, dan 1080p30 dengan 4 input pada ~28 fps. Sasaran 6 × 1080p60 memerlukan backend OpenGL yang dirancang.
- Belum ada input NDI (SDK proprietari), kawalan PTZ, output AUX atau USK kedua.
- Kamera maya Windows (1.2) dikompil dan dibungkus oleh CI sahaja; protokolnya diuji dengan pengurus tiruan (`tst_vcam`). Uji pada Windows 11 sebenar sebelum acara penting. Video sahaja — audio Meet dipilih berasingan.
- SuperSource 3×2 pada 1080p menambah kira-kira 4–6 ms setiap bingkai pada 2 teras.
- Pakej MSI/EXE dan AppImage dibina oleh CI (`.github/workflows/release.yml`). Pakej DEB telah dibina dan diuji pasang/nyahpasang pada Ubuntu 24.04 (asas Linux Mint 22).

## Lesen

GPL-3.0-or-later. Komponen pihak ketiga (Qt, GStreamer, FFmpeg/libav, OpenH264, SQLite, fon Barlow, AkVirtualCamera untuk Windows) disenaraikan dalam `LICENSES/THIRD_PARTY.md`.
