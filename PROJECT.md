# PHOSPHOR

A landscape picture frame beside an Apple II doubles as a keyboard-driven computer. From across the room it should feel calm and legible. Up close, a blinking prompt invites exploration. The visual reference is early home computing, with modern data, color and interaction.

## Night Lake 0.1

The first build runs manually on the Pi. Boot still opens the console. The blinking cursor is visual only in this version.

The sun rises gold over the left ridge at 06:00, passes above the clock at noon and sets orange on the right at 18:00. The reflection follows its horizontal position. The sun follows a smooth parabolic arc behind the clock digits using fixed local hours. At night, only stars light the sky. Keep the lake ripples without a moon reflection.

| Key | Action |
| --- | --- |
| 1 | Dawn at 06:00 |
| 2 | Morning at 09:00 |
| 3 | Noon at 12:00 |
| 4 | Afternoon at 15:00 |
| 5 | Dusk at 18:00 |
| 6 | Night at 23:00 |
| 0 | Return to live local time |
| G | Toggle the border and circle test |
| Escape | Exit to the console |

When dimmed, the first ordinary key wakes the display. Escape always exits. The sensor keeps the clock bright for five minutes after activity. If the input is unavailable, the clock stays bright. Dimming changes pixels only.

Build with C++17, pkg-config and SDL3. Run these commands in the Pi project directory after exiting any running copy.

```sh
cd ~/phosphor
make test
make
SDL_VIDEO_DRIVER=kmsdrm ./build/phosphor
```

The SSH-launched wall test logs to `~/phosphor/build/live.log`. Run `make test` on the Mac for offline frame and wake tests without SDL. With SDL3 and pkg-config installed, use `make && ./build/phosphor --window --simulate --idle 5` for a windowed keyboard wake test.

Optional flags include `--gpio 17`, `--active-low`, `--idle 300` (seconds), `--no-gpio`, `--no-glow`, `--no-scan`, `--scene 0` through `--scene 6`, `--grid` and `--seconds 10` for timed exit. Simulation substitutes a continuously idle input.

## Start here on the Mac

The Raspberry Pi 3 Model B Rev 1.2 runs Debian GNU/Linux 13 (trixie) with kernel `6.18.65+rpt-rpi-v8` (`aarch64`). It has a physical keyboard and no mouse.

To collect a display inventory, run `sh pi-display.sh` on the Pi. Run `python3 -u pi-motion.py` for the guided input test. Keep connection settings and captures in the local hardware log.

## Display inventory

- Use **1280 × 720 at 60 Hz** for the first layout. `kmsprint` reports this active mode on `card0-HDMI-A-1` with a matching primary plane. The display also advertises 1920 × 1080, which matches the virtual size of `fb0`. Neither establishes the panel's native resolution.
- SDL3 runtime and development packages are installed at `3.2.10+ds-1`.
- `/dev/dri/card0` belongs to `root:video` and `/dev/dri/renderD128` to `root:render`. Both have mode `0660`.

## Motion input

Use **BCM 17, active high** as the provisional default for the sensor installed for MagicMirror². Keep the pin and polarity configurable. Only BCM 17 changed across the 28 sampled inputs. Proceed with the clock and motion wake now. The empty-room check can wait.

The local hardware log (`HARDWARE.md`, excluded from Git) contains wiring observations, display modes and connection commands.

## Pi 3 implementation plan

Start with **Night lake** as the 720p clock screen. Keep the lake, mountains and pines fixed. Vary sky color, sunlight, stars and reflections gradually with local time. Use 06:00 dawn and 18:00 dusk as initial design estimates. Update lighting once per minute, independently of motion dimming. On wake, show the current scene. Redraw on changes and measure CPU usage and input latency on the Pi before adding glow, animations or photo transitions. Keep sensor input separate from rendering so the Mac build can simulate motion.

The Pi build ran on SDL3 with KMSDRM and the OpenGL renderer at 1280×720 and 60 Hz. No startup service is installed.

## First wall test — offline clock and motion wake

1. Launch a fullscreen test from the Pi console. Log the selected driver, renderer, actual pixel dimensions and refresh rate. Draw a one-pixel border and circles to check cropping and aspect ratio. Escape should restore the console.
2. Show local time and date with a large green pixel clock, dark background and generous margins. Check readability from across the room. Preview dawn, morning, noon, afternoon, dusk and night without changing the Pi clock. Check that the time and date stay readable in each scene.
3. Use motion on BCM 17 to restore the clock from a dim state. Start with a configurable five-minute quiet interval. Keep the clock bright while motion is active. Keyboard activity also resets the dim timer. If the sensor is unavailable, keep the clock visible. Test repeated motion, quiet periods and keyboard wake. Dimming applies to the rendered image only.

## Later keyboard features

1. Press Space to reveal a prompt. Support HELP, arrow-key selection, Enter to open and Escape to return. After a configurable idle interval, return to the clock. Verify that the wake key never triggers a command. Motion must never open the prompt, interrupt a game or extend a keyboard session.
2. Hide an original keyboard game behind a secret command. For example, steer a firefly between stars with the arrow keys. Escape returns to the frame. Pause play on idle.

## Next iterations

- Replace fixed dawn and dusk times with local sunrise and sunset calculated offline from the date and a configured location. Keep the fixed schedule as a fallback.
- Let weather influence the lake scene through clouds, rain or snow. When data is unavailable or stale, fall back to the time-based scene.
- Add weather and calendar panels one at a time. Fetch asynchronously, cache the last successful response and show its age when offline. The clock should always work.
- Rotate personal photographs and original pixel scenes. Try amber and paperwhite palettes and a dim evening setting.
- Keep credentials, SSH details and personal content local. Use a private GitHub repository for source history.
- Develop on the Mac with a window matching the panel aspect ratio. Test on the Pi over the local network. Once manual startup and exit work, configure systemd and verify a cold boot, network loss and recovery.

Next, check readability and cropping on the wall, physical key response, and wake after five minutes of quiet. Keep boot integration separate until these pass.
