# Seni bina / Architecture

```
 Input devices ─► SourceManager (1 GStreamer pipeline per slot → appsink BGRx)
                        │  frame(i)  (NO SIGNAL slate if stale, auto-reconnect)
 SwitcherEngine ──snapshot()──► Compositor thread (QPainter, Program fps)
   (state machine,              ├─ M/E: transition + USK + PIP ──► "clean"
    transitions, keyers)        ├─ + DSK + FTB ──────────────────► "program"
        ▲                       ├─ preview, mv0..mv6, mvclean (adaptive rate)
        │                       └─ iso0..iso5 (only while ISO recording)
   QML UI ◄── FrameHub (mailbox) ──► OutputManager ─► OutputSession pipelines
                                          ▲            (appsrc → H.264/AAC → MKV/MP4 | FLV→RTMP | TS→SRT | v4l2sink)
 AudioEngine (1 GStreamer graph) ─master appsink─┘
   8 × [src→gain→EQ→gate→comp→delay→fader→level→tee] → Program mixer → limiter → master
                                                    → Monitor mixer (solo/PFL) → headphones
```

## Module map (white paper 4.4)

| # | Module | Source |
|---|---|---|
| 1 | Device Discovery | `src/capture/DeviceDiscovery.*` (GstDeviceMonitor) |
| 2–4 | Input Manager, Video Capture, Decoder | `src/capture/SourceManager.*` |
| 5 | Frame Synchronizer | Compositor pulls the latest frame of every source on its own clock; appsrc re-timestamps outputs |
| 6 | Preview & Multiview | `src/compositor/Compositor.cpp` (`preview`, `mv*` channels) |
| 7–8 | Switcher & Transition Engine | `src/switcher/SwitcherEngine.*` |
| 9–10 | Compositor & Graphics Engine | `src/compositor/Compositor.*` (transitions, chroma/luma, PIP, logo, lower third, stinger) |
| 11–13 | Audio Capture, Mixer, DSP | `src/audio/AudioEngine.*` |
| 14–16 | Recording, Streaming, Virtual Camera | `src/recording/OutputManager.*`, `OutputSession.*` |
| 17 | Media Player | MP1 generator + looping file inputs (`SourceManager`) |
| 18 | Macro Engine | `src/macro/MacroEngine.*`, `resources/macros/default.json` |
| 19 | System Monitor | `src/monitoring/SystemMonitor.*`, `src/platform/*` |
| 20 | Configuration Manager | `src/core/ConfigManager.*` (SQLite) |
| 21 | Project Manager | Settings persistence in `Application::saveSettings()` (full project files: roadmap) |
| 22 | Installer & Update Manager | `packaging/`, `scripts/`, CI. In-app update check: roadmap (white paper 12) |

## Threads

- **GUI thread**: QML, SwitcherEngine (ticked every 8 ms), AudioEngine control, OutputManager.
- **Compositor thread**: renders all video channels; never blocked by the UI.
- **GStreamer streaming threads**: capture, encoding, audio. Frames cross threads only through `FrameHub`
  (mutex-protected, implicitly-shared `QImage`) and `appsrc` push calls.

## Design rules taken from the white paper

- QML never "just changes a colour": every control calls an engine method (5.12).
- Program quality is never changed silently; the System Monitor only suggests actions (6.3).
- A lost input shows a flashing slate, never a frozen frame (5.4).
- Stopping a recording sends EOS and waits for the muxer to finish (5.8, risk "Rakaman rosak").
- User data lives in the user's folders, never in the install folder (11.6–11.7).
- The stream key is held in memory only.

## Rendering backend

`Compositor::drawTransition`, `buildKeyMatte` and `drawDownstream` are the reference implementation and are covered
by unit tests. A GPU backend (OpenGL/Vulkan through Qt RHI) can replace them for 6 × 1080p60 without touching the
switcher, audio, outputs or UI.
