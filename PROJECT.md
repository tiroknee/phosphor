# PHOSPHOR

A landscape picture frame beside an Apple II doubles as a keyboard-driven computer. From across the room it should feel calm and legible. Up close, a blinking prompt invites exploration. The visual reference is early home computing, with modern data, color and interaction.

## Night Lake clock

PHOSPHOR 0.2 runs manually on the Pi. Boot still opens the console. Press Space at the clock to open [Lakeside](#lakeside-02).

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
| Space | Open Lakeside and resume live time |
| Escape | Exit to the console from the clock |

When dimmed, the first ordinary key wakes the display. Escape at the clock exits. By default, the sensor keeps the clock bright for five minutes after activity. If the input is unavailable, the clock stays bright. Dimming changes pixels only.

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

Use **BCM 17, active high** as the provisional default for the sensor installed for MagicMirror². Keep the pin and polarity configurable. Only BCM 17 changed across the 28 sampled inputs. A controlled empty-room test remains pending.

The local hardware log (`HARDWARE.md`, excluded from Git) contains wiring observations, display modes and connection commands.

## Pi 3 rendering

Night Lake keeps the terrain fixed and varies sky color, sunlight, stars and reflections with local time. The display updates lighting once per minute, independently of motion dimming. On wake, the current scene is already rendered.

The Pi build ran on SDL3 with KMSDRM and the OpenGL renderer at 1280×720 and 60 Hz. No startup service is installed.

## Wall test — offline clock and motion wake

1. Launch a fullscreen test from the Pi console. Log the selected driver, renderer, actual pixel dimensions and refresh rate. Draw a one-pixel border and circles to check cropping and aspect ratio. Escape should restore the console.
2. Show local time and date with a large green pixel clock, dark background and generous margins. Check readability from across the room. Preview dawn, morning, noon, afternoon, dusk and night without changing the Pi clock. Check that the time and date stay readable in each scene.
3. Use motion on BCM 17 to restore the clock from a dim state. Start with a configurable five-minute quiet interval. Keep the clock bright while motion is active. Keyboard activity also resets the dim timer. If the sensor is unavailable, keep the clock visible. Test repeated motion, quiet periods and keyboard wake. Dimming applies to the rendered image only.

## Lakeside 0.2

Space opens the Lakeside prompt over Night Lake. Keep the clock in the header. Show four selections in this order.

| Selection | Action |
| --- | --- |
| WEATHER | Show sample conditions, wind and a three-day forecast. |
| TODAY | Open the current day’s agenda with sample events. Left and Right browse adjacent days. T returns to today. |
| SETTINGS | Adjust display preferences and weather units. Imperial uses °F and mph. Metric uses °C and km/h. Apply the choice to current conditions and all forecast temperatures. |
| ABOUT | Show PHOSPHOR, the version and the fictional (C) 1982 IROKNEE copyright line. Omit platform details. |

Arrow keys select a command. Enter opens it. Typing its name and pressing Enter does the same. Escape returns from a page to Lakeside. Press Escape again to return to Night Lake. Holding Escape moves only one level.

## Settings and persistence

Use Up and Down to select a row. Left and Right adjust the value. Enter cycles forward. Changes take effect immediately and save locally to `$XDG_CONFIG_HOME/phosphor/settings`, falling back to `~/.config/phosphor/settings`. A missing or invalid file loads defaults. A write failure shows SAVE FAILED and leaves edits active for this session.

| Setting | Default | Choices and behavior |
| --- | --- | --- |
| Units | Imperial | Imperial (°F, mph) or Metric (°C, km/h) for Weather |
| Phosphor | Green | Green preserves the landscape colors. Amber and Paperwhite tint the whole display. |
| Clock | 12 hour | 12 or 24 hours, including Today appointments |
| Scanlines | On | On or off |
| Glow | On | On or off |
| Brightness | 100% | 0–100% in 10% steps. Changes pixel intensity. Lakeside stays at least 30% bright so Space can recover a dark clock. |
| Motion | On | Off ignores the sensor and disables automatic dimming. Missing GPIO also prevents automatic dimming. |
| Dim after | 5 minutes | 1, 5, 10, 15 or 30 minutes since the last key or motion. Applies to the clock only. |
| Idle return | 2 minutes | 30 seconds, 1, 2 or 5 minutes since the last key. Motion never extends a Lakeside session. |

The command-line flags `--no-scan`, `--no-glow`, `--no-gpio` and `--idle` override the corresponding saved behavior for that run. The first ordinary key when dimmed wakes the clock only. A second Space opens the menu.

## Follow-up backlog

### Settings and display

- [ ] Location by city or ZIP code. Store coordinates and time zone locally for weather and offline sunrise calculations.
- [ ] Night mode with scheduled evening brightness and automatic morning recovery, independent of motion dimming.
- [ ] Screen protection with small periodic pixel shifts. Test the edges for clipping at 720p and 1080p.
- [ ] Restore defaults with confirmation. Reset preferences while preserving personal data and calendar connections.
- [ ] Week start on Sunday or Monday if a multi-day view returns. Keep Today as the default.
- [ ] Evaluate monitor power management separately from software brightness.

### Data and interaction

- [ ] Replace the sample forecast with live weather. Fetch asynchronously, cache the latest successful response and show its age when offline. Keep the clock available.
- [ ] Connect Today to a user-selected calendar. Handle all-day events, time zones, empty days, scrolling on busy days and offline access. Keep credentials and personal content local.
- [ ] Calculate sunrise and sunset locally from the date and location. Fall back to the fixed schedule. Retain the moonless night.
- [ ] Let weather affect the lake through clouds, rain and snow. Fall back to the time-based scene when readings are stale.
- [ ] Rotate personal photographs and original pixel scenes.
- [ ] Add an original game behind a secret command. Pause on keyboard inactivity and keep motion from interrupting play.

### Hardware and startup

- [ ] Check wall readability, calibration, physical selection keys and Escape navigation. Test a full five-minute quiet interval and motion wake.
- [ ] Measure CPU usage and input latency on the Pi. Verify the desktop SDL window on the Mac.
- [ ] After manual startup and exit checks, configure systemd and verify cold boot, crash recovery, network loss and recovery. Keep the local console available for maintenance.
