# Panduan Pengguna — Virtual ATEM Studio 1.1

> Panduan yang sama tersedia dalam aplikasi (butang **Panduan** atau kekunci **H**), dalam Bahasa Melayu dan English.

## 1. Mula pantas

Virtual ATEM Studio mengikut aliran kerja switcher siaran: anda **menyediakan** sumber dalam Preview, kemudian **menghantarnya** ke Program.

1. Sambungkan kamera melalui capture card / webcam, kemudian buka **Peranti** dan tetapkan setiap slot CAM.
2. Pilih kamera pada baris **PREVIEW** (hijau) atau tekan **1**–**6**.
3. Pilih jenis transisi dan tempohnya.
4. Tekan **AUTO** (Enter) untuk transisi, atau **CUT** (Space) untuk pertukaran serta-merta.
5. Hidupkan lower third (**L**) apabila penceramah mula bercakap.
6. Tekan **REC** untuk merakam Program ke folder rakaman.

## 2. Preview, Program & warna

**Preview** (bingkai hijau) ialah sumber yang sedang disediakan. **Program** (bingkai merah) ialah output langsung yang dirakam, distrim dan dihantar ke kamera maya.

| Hijau | Preview atau fungsi dipilih |
|---|---|
| Merah | Program, ON AIR, rakaman, status kritikal |
| Kuning | Transisi, amaran, perlu perhatian |
| Biru | Pilihan aktif (Virtual Camera, Independent Audio) |
| Kelabu | Tidak aktif atau tidak tersedia |

Status tidak bergantung pada warna sahaja — label juga berubah (PGM, PVW, NO SIG, ON AIR / OFF).

## 3. Sumber, bus & multiview

Baris **PROGRAM** memotong terus ke udara (hot cut). Baris **PREVIEW** hanya menyediakan sumber.

- **CAM1–CAM6**: input kamera (bilangan ikut profil).
- **MP1**: media player terbina (gelung "siaran akan bermula").
- **BARS**: color bars. **BLK**: hitam.

**Multiview** memaparkan semua input dengan tally: merah = di Program (termasuk sumber keyer), hijau = Preview. Klik jubin untuk Preview, klik dua kali untuk terus ke Program. Input yang terputus memaparkan **TIADA SIGNAL** berkelip — bukan imej beku — dan disambung semula secara automatik.

## 4. Transisi, CUT & AUTO

**CUT** menukar serta-merta. **AUTO** menjalankan transisi pilihan mengikut tempoh.

| MIX | Campuran lembut dua sumber |
|---|---|
| DIP | Melalui warna perantara |
| WIPE | Kiri→kanan, atas→bawah, bulatan, pepenjuru |
| STINGER | Animasi jenama menutup skrin |
| FADE | Pudar ke hitam lalu masuk sumber baharu |

Tempoh 250 ms, 500 ms, 1 s, 2 s atau tersuai (40–10000 ms). **T-BAR** untuk transisi manual. **FTB** memudarkan Program ke hitam. **SWAP** menukar Preview dan Program tanpa transisi.

## 5. Keyer & grafik

- **USK Chroma Key**: buang latar hijau/biru daripada sumber fill. Laras Ambang dan Kelembutan; spill suppression mengurangkan pantulan hijau.
- **Luma Key**: buang kawasan gelap.
- **PIP**: tetingkap sumber kedua; pilih kedudukan dan saiz.
- **DSK 1 Logo**: lencana LANGSUNG atau logo PNG anda.
- **DSK 2 Lower third**: nama dan jawatan, kemas kini serta-merta.

USK dan PIP berada dalam M/E (kelihatan di Preview dan Program). DSK berada di hujung rantaian dan tidak muncul dalam Clean Feed.

## 6. Audio mixer

Lapan saluran logik dan Master dengan limiter −1 dBFS. Meter dibaca terus daripada enjin audio.

- **ON / AFV / OFF**: AFV aktif hanya apabila kamera berkaitan di Program, dengan crossfade semasa transisi.
- **Independent Audio** (disyorkan untuk persidangan): mikrofon tidak terputus apabila kamera ditukar.
- **M** mute, **S** solo — monitor fon kepala mendengar saluran solo sahaja.
- Klik nama saluran untuk sumber (mikrofon / USB interface), gain, EQ 3-jalur, compressor, noise gate, delay dan routing.

Sasarkan pertuturan sekitar −18 hingga −12 dBFS.

## 7. Rakaman, strim & output

- **REC** merakam Program (H.264 + AAC) ke MKV atau MP4 dalam folder rakaman. Henti meminta pengesahan dan fail ditutup dengan selamat; MKV kekal boleh dibaca walaupun kuasa terputus.
- **ISO 6 input**: rakam setiap kamera secara berasingan — berat (~9 GB/jam setiap aliran).
- **STREAM**: RTMP (YouTube, Facebook) atau SRT. Kunci strim tidak disimpan.
- **Virtual Camera**: Linux menggunakan v4l2loopback.
- **Clean Feed**: output tanpa DSK.

Encoder perkakasan (NVENC, Quick Sync, VA-API, AMF, Media Foundation) dipilih automatik jika tersedia, jika tidak OpenH264.

## 8. Makro

Makro menjalankan urutan operasi dengan satu tekan. Esc menghentikan makro. Makro tersuai boleh ditambah dalam **macros.json** di folder data pengguna.

## 9. Peranti & sumber

Buka **Peranti** untuk menamakan input, memilih kamera/capture card yang dikesan, memuatkan fail video atau imej, dan mensimulasikan kehilangan signal untuk latihan.

**Penting:** port HDMI laptop biasanya output sahaja. Kamera HDMI memerlukan peranti capture. Label "4K" tidak membuktikan semua input boleh digunakan serentak.

## 10. Profil & mod adaptif

| Basic | 2 input · 720p30 |
|---|---|
| Standard | 4 input · 1080p30 |
| Professional | 6 input · 1080p60 |

Sistem mengesan CPU, RAM, GPU dan encoder lalu mencadangkan profil. Jika beban tinggi, jalur amaran kuning muncul dengan cadangan. **Kualiti Program tidak pernah diubah secara senyap.**

## 11. Pintasan papan kekunci

| 1–6 | CAM1–CAM6 ke Preview |
|---|---|
| 7 8 0 | MP1, BARS, BLK ke Preview |
| Shift+nombor | Terus ke Program |
| Space | CUT |
| Enter | AUTO |
| F | Fade to Black |
| C / P | Chroma key / PIP |
| K / L | Logo / Lower third |
| R | REC |
| H / F1 | Panduan |
| Esc | Tutup dialog / henti makro |

## 12. Penyelesaian masalah

| Butang kamera kelabu | Input di luar profil semasa. |
|---|---|
| TIADA SIGNAL | Semak kabel, kuasa kamera, pemacu capture card. Aplikasi cuba menyambung semula setiap 2 saat. |
| Tepi chroma kasar | Naikkan Kelembutan, ratakan pencahayaan, hidupkan spill suppression. |
| Lampu clip merah | Turunkan gain atau hidupkan compressor. |
| FPS jatuh | Kurangkan Multiview, matikan ISO, pilih profil lebih rendah. |
| Kamera maya tiada (Linux) | sudo modprobe v4l2loopback exclusive_caps=1 |

## 13. Data & privasi

Tetapan disimpan dalam SQLite di folder data pengguna (Linux: ~/.local/share/VirtualATEMStudio, Windows: %APPDATA%\VirtualATEMStudio). Rakaman disimpan dalam folder Video anda. Nyahpasang biasa tidak memadam tetapan atau rakaman. Aplikasi berfungsi sepenuhnya secara offline.

---

# User Guide (English summary)

## 1. Quick start

Virtual ATEM Studio follows the broadcast switcher workflow: you **cue** a source in Preview, then **send** it to Program.

1. Connect cameras through a capture card / webcam, then open **Devices** and assign each CAM slot.
2. Pick a camera on the **PREVIEW** row (green) or press **1**–**6**.
3. Choose a transition type and duration.
4. Press **AUTO** (Enter) for a transition, or **CUT** (Space) for an instant switch.
5. Bring in the lower third (**L**) when the speaker starts.
6. Press **REC** to record Program to the recording folder.

## 2. Preview, Program & colours

**Preview** (green frame) is the source being prepared. **Program** (red frame) is the live output that is recorded, streamed and sent to the virtual camera.

| Green | Preview or selected function |
|---|---|
| Red | Program, ON AIR, recording, critical |
| Yellow | Transition, warning, attention |
| Blue | Active option (Virtual Camera, Independent Audio) |
| Grey | Inactive or unavailable |

Status never relies on colour alone — labels change too (PGM, PVW, NO SIG, ON AIR / OFF).

## 3. Sources, buses & multiview

The **PROGRAM** row cuts straight to air (hot cut). The **PREVIEW** row only cues a source.

- **CAM1–CAM6**: camera inputs (count depends on profile).
- **MP1**: built-in media player ("starting soon" loop).
- **BARS**: colour bars. **BLK**: black.

**Multiview** shows every input with tally: red = on Program (including keyer sources), green = Preview. Click a tile to cue it, double-click to take it to Program. A disconnected input shows a flashing **NO SIGNAL** — never a frozen frame — and reconnects automatically.

## 4. Transitions, CUT & AUTO

**CUT** switches instantly. **AUTO** runs the selected transition over its duration.

| MIX | Smooth blend |
|---|---|
| DIP | Through an intermediate colour |
| WIPE | Left→right, top→bottom, circle, diagonal |
| STINGER | Branded animation covers the screen |
| FADE | Fades to black, then up on the new source |

Durations 250 ms, 500 ms, 1 s, 2 s or custom (40–10000 ms). **T-BAR** for manual transitions. **FTB** fades Program to black. **SWAP** exchanges Preview and Program with no transition.

## 5. Keyers & graphics

- **USK Chroma Key**: removes a green/blue background from the fill source. Adjust Threshold and Softness; spill suppression reduces green reflections.
- **Luma Key**: removes dark areas.
- **PIP**: a second-source window; choose position and size.
- **DSK 1 Logo**: LIVE badge or your PNG logo.
- **DSK 2 Lower third**: name and title, updated instantly.

USK and PIP live in the M/E (seen on Preview and Program). DSKs are at the end of the chain and are not in the Clean Feed.

## 6. Audio mixer

Eight logical channels and a Master with a −1 dBFS limiter. Meters are read straight from the audio engine.

- **ON / AFV / OFF**: AFV is live only when its camera is on Program, with a crossfade during transitions.
- **Independent Audio** (recommended for conferences): microphones never drop when cameras change.
- **M** mute, **S** solo — the headphone monitor hears only soloed channels.
- Click a channel name for source (microphone / USB interface), gain, 3-band EQ, compressor, noise gate, delay and routing.

Aim for speech around −18 to −12 dBFS.

## 7. Recording, streaming & output

- **REC** records Program (H.264 + AAC) to MKV or MP4 in the recording folder. Stopping asks for confirmation and the file is closed safely; MKV stays readable even after a power cut.
- **ISO 6 inputs**: records every camera separately — heavy (~9 GB/hour per stream).
- **STREAM**: RTMP (YouTube, Facebook) or SRT. The stream key is never saved.
- **Virtual Camera**: Linux uses v4l2loopback.
- **Clean Feed**: output without DSKs.

Hardware encoders (NVENC, Quick Sync, VA-API, AMF, Media Foundation) are chosen automatically when present; otherwise OpenH264.

## 8. Macros

Macros run a sequence of operations with one press. Esc stops a macro. Custom macros can be added in **macros.json** in the user data folder.

## 9. Devices & sources

Open **Devices** to rename inputs, pick a detected camera/capture card, load a video or image file, and simulate signal loss for training.

**Important:** a laptop HDMI port is usually output only. HDMI cameras need a capture device. A "4K" label does not prove that all inputs work at the same time.

## 10. Profiles & adaptive mode

| Basic | 2 inputs · 720p30 |
|---|---|
| Standard | 4 inputs · 1080p30 |
| Professional | 6 inputs · 1080p60 |

The system detects CPU, RAM, GPU and encoders and recommends a profile. Under heavy load a yellow warning bar offers suggestions. **Program quality is never changed silently.**

## 11. Keyboard shortcuts

| 1–6 | CAM1–CAM6 to Preview |
|---|---|
| 7 8 0 | MP1, BARS, BLK to Preview |
| Shift+number | Straight to Program |
| Space | CUT |
| Enter | AUTO |
| F | Fade to Black |
| C / P | Chroma key / PIP |
| K / L | Logo / Lower third |
| R | REC |
| H / F1 | Guide |
| Esc | Close dialog / stop macro |

## 12. Troubleshooting

| Camera button greyed out | Input is outside the current profile. |
|---|---|
| NO SIGNAL | Check cable, camera power, capture driver. The app retries every 2 seconds. |
| Rough chroma edges | Raise Softness, light evenly, enable spill suppression. |
| Red clip light | Lower gain or enable the compressor. |
| FPS drops | Lower Multiview, disable ISO, pick a lower profile. |
| No virtual camera (Linux) | sudo modprobe v4l2loopback exclusive_caps=1 |

## 13. Data & privacy

Settings live in SQLite in the user data folder (Linux: ~/.local/share/VirtualATEMStudio, Windows: %APPDATA%\VirtualATEMStudio). Recordings go to your Videos folder. A normal uninstall never deletes settings or recordings. The app works fully offline.
