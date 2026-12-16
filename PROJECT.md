# PHOSPHOR

A landscape picture frame beside an Apple II doubles as a keyboard-driven computer. From across the room it should feel calm and legible. Up close, a blinking prompt invites exploration. The visual reference is early home computing, with modern data, color and interaction.

## Lake clock

PHOSPHOR 1.0 RC2 uses a [systemd user service](docs/raspberry-pi.md#standalone-pi) on the Pi. The console remains available for maintenance. Press Space at the clock to open [Lakeside](#lakeside-10-rc2).

The sun rises gold over the left ridge, passes above the clock near solar noon and sets orange on the right. The reflection follows its horizontal position. The sun follows a smooth parabolic arc behind the clock digits. Live time follows the configured daylight interval. Keys 1–6 keep fixed reference scenes. At night, only stars light the sky. The default sky is moonless. The optional moon has no reflection.

| Key | Action |
| --- | --- |
| 1 | Dawn at 06:00 |
| 2 | Morning at 09:00 |
| 3 | Noon at 12:00 |
| 4 | Afternoon at 15:00 |
| 5 | Dusk at 18:00 |
| 6 | Night at 23:00 |
| P | Preview the next pixel landscape |
| A | Preview a flock and scene animation for 21 seconds. On Lake a fish jumps after two seconds. |
| M | Toggle the moon phase preview |
| W | Cycle clouds, rain, snow, storm, fog, clear and live weather |
| 0 | Restore the saved scene, moon setting, live local time and weather |
| G | Toggle the border and circle test |
| Space | Open Lakeside and resume live time |
| Escape | Stay on the clock. In Lakeside, go back one level. |
| Ctrl+C | Exit to the console from any page |

When sleeping or dimmed, the first ordinary key wakes the display. Ctrl+C still exits. By default, the sensor keeps the clock bright for five minutes after activity. If the input is unavailable, the clock stays bright. Sleep requests HDMI standby through SDL’s DRM descriptor. Dim reduces pixel brightness.

Build with C++17, pkg-config and SDL3. Use Python 3.9+ for the weather helper and tests. Run these commands in the Pi project directory after stopping the service with `systemctl --user stop phosphor`. Include libdrm development headers for HDMI standby and libsystemd development headers for the service watchdog.

```sh
cd ~/phosphor
make test
make
SDL_VIDEO_DRIVER=kmsdrm ./build/phosphor
```

Resume managed operation with `systemctl --user start phosphor`. Run `make test` on the Mac for offline frame and wake tests without SDL. With SDL3 and pkg-config installed, use `make && ./build/phosphor --window --simulate --idle 5` for a windowed keyboard wake test.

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

Lake keeps the terrain fixed and varies sky color, sunlight, stars and reflections with local time. The display updates lighting once per minute. During HDMI standby the app pauses rendering, polls for motion and keys, and continues weather and calendar updates. Wake redraws the current minute.

The Pi build ran on SDL3 with KMSDRM and the OpenGL renderer at 1280×720 and 60 Hz. The service starts without waiting for the network. Weather and calendar helpers retain their last good caches and retry failed fetches after five minutes. The clock depends on the Pi’s system time, which can be inaccurate after a power loss until time sync succeeds.

On the Pi, a timed idle simulation changed HDMI DPMS to Off and the display controller to inactive. A separate run with a two-second timeout observed BCM 17 transition from idle to active, HDMI return to On and the 720p mode resume. Verify the panel visually during a full idle interval. Unsupported DRM outputs and multiple active connectors fall back to dimming.

## Wall test — offline clock and motion wake

1. Launch a fullscreen test from the Pi console. Log the selected driver, renderer, actual pixel dimensions and refresh rate. Draw a one-pixel border and circles to check cropping and aspect ratio. Escape should leave the clock running. Ctrl+C should restore the console.
2. Show local time and date with a large green pixel clock, dark background and generous margins. Check readability from across the room. Preview dawn, morning, noon, afternoon, dusk and night without changing the Pi clock. Check that the time and date stay readable in each scene.
3. Use motion on BCM 17 to restore the clock from standby. Start with a configurable five-minute quiet interval. Keep the clock bright while motion is active. Keyboard activity also resets the dim timer. If the sensor is unavailable, keep the clock visible. Test repeated motion, quiet periods and keyboard wake.

## Lakeside 1.0 RC2

Space opens the Lakeside prompt over Lake. Keep the clock in the header. Show four selections in this order.

| Selection | Action |
| --- | --- |
| WEATHER | Show current conditions, wind, three forecast days, sunrise, sunset and data age. |
| TODAY | Open the current day’s agenda from Google Calendar. Left and Right browse days. Up and Down scroll. T returns to today. R refreshes. |
| SETTINGS | Adjust display preferences and weather units. Imperial uses °F and mph. Metric uses °C and km/h. Apply the choice to current conditions and all forecast temperatures. |
| ABOUT | Show PHOSPHOR, the version and the fictional (C) 1986 - 2026 IROKNEE copyright line. Omit platform details. |

Tab opens the clock key reference. Tab, Enter or Escape returns to the menu. Arrow keys select a command. Enter opens it. Typing its name and pressing Enter does the same. Escape returns from a page to Lakeside. Press Escape again to return to the clock. Holding Escape moves only one level.

## Today

[Connect one Google Calendar](docs/raspberry-pi.md#google-calendar) with a private, read-only iCal address. The Pi fetches the feed in a separate process every ten minutes and retries failures after five minutes. The feed must fit in 8 MiB. Press R to request an immediate refresh. Repeated requests during a sync share the same update. The footer shows SYNCING, JUST SYNCED or the age of the last successful sync. A failed refresh keeps the last good agenda and shows its age. Dates outside the stored range are labeled separately from empty days.

The helper expands recurring appointments from seven days ago through 31 days ahead. Timed events use the clock zone. Events with no explicit time zone keep their wall-clock time in that zone. All-day dates stay on their calendar day. Overnight entries show CONTINUED on subsequent days. Three rows fit at once. The visible range appears under the appointments on busy days. NEXT marks the earliest upcoming timed appointment. Finished appointments dim at their end time. All-day events stay bright until the day ends.

The live clock shows a silent modal before the next timed appointment using the Reminder setting. It overrides motion sleep, rounds remaining minutes up and closes at the start time. Escape dismisses that start time for the session. The modal uses the same calendar freshness checks as Next on clock and shows a generic label unless clock titles are enabled.

Next on clock is opt-in. It shows the next timed appointment in the synced range with a date for later days. The readout hides during scene and weather previews, after a failed sync and when the cache reaches 20 minutes old.

The private address (`google.ical`) and minimal cache (`agenda`) live beside the preferences with owner-only file permissions. The cache holds dates, minutes, start and end timestamps and up to 28 display characters per title, plus sync metadata. Full calendar responses stay in memory. By default, titles appear only on TODAY.

## Weather and daylight

- **Location** accepts a five-digit US ZIP from Settings. Enter starts editing, Backspace corrects a digit, Enter submits and Escape cancels. Before launching, the helper also accepts `python3 weather.py --location "City, State"` with the full state name. Ambiguous or missing results leave the previous location in place.
- [Open-Meteo geocoding](https://open-meteo.com/en/docs/geocoding-api) receives the submitted ZIP or city during setup. The saved `location` file beside the preferences holds the city name, coordinates rounded to two decimals and time zone. PHOSPHOR uses the chosen zone for its clock and Today without changing the OS time zone.
- An asynchronous Python helper requests the [Open-Meteo forecast](https://open-meteo.com/en/docs) with city coordinates and time zone at startup and every 30 minutes. Failed requests retry after five minutes. The last successful `forecast` file is replaced atomically. A city change invalidates mismatched data. Missing days show dashes.
- Current conditions use 11 distinct pixel symbols. Partly cloudy shows a sun or stars behind a cloud. Storm uses a lightning bolt. Freezing drizzle and freezing rain use icicles. Run `make test` to compare the four revised symbols in `build/symbols.ppm`.
- Weather shows the age of the current conditions. CACHED indicates a failed refresh or data older than two hours. Without a matching cache, the page shows an unavailable state. The clock and sun continue offline.
- Solar timing uses the [NOAA solar equations](https://gml.noaa.gov/grad/solcalc/solareqns.PDF) with local date, coordinates and the UTC offset at local noon. Times are estimates rounded to the minute. With no location or no usable sunrise/sunset pair, the display uses 06:00 and 18:00. The optional moon fades under cloud cover.

## Living landscapes

The clock caches the terrain and text. Each animation frame starts with a clean copy, paints the scene details, then adds weather. The clock, date, prompt, conditions and appointment use a shared protection mask. Menus and photos skip this layer. Animation time pauses while dimmed or asleep.

- All three scenes get irregular crossings of one to four birds, with a new flight in each 86-second window. Canyon birds have wider wings and a slower glide. Daylight brings drifting clouds and Canyon shadows. Shooting stars appear occasionally when the sky is dark and clear enough.
- Lake adds shimmering highlights and mist. One fish jumps in each 111-second window. The body follows the tangent of an arc above open water east of Wizard Island, with expanding rings at takeoff and landing.
- Seattle’s double-ended ferry crosses in alternating directions with a trailing wake. The Great Wheel turns slowly and a few downtown lights vary after dark.
- The animation scheduler uses a random offset within each window. Drawing the same instant twice gives the same image. The renderer requests faster updates for short jumps, birds and meteors and fewer frames between appearances.

### Pi 3 performance check

The short KMSDRM comparison used the Lake noon preview at 1280×720 with a 60 Hz display, default visual settings and GPIO disabled. Each CPU sample covers six seconds of process time as a percentage of one core. The menu samples measure synthetic SDL Space events through the return from the first menu presentation. Physical keyboard and panel latency are outside this measurement.

| Preview | 0.6 CPU | 0.7 CPU | 0.6 menu (ms) | 0.7 menu (ms) |
| --- | ---: | ---: | --- | --- |
| Clear | 3.2% | 10.8% | 139, 102, 103 | 139, 102, 103 |
| Storm | 27.5% | 28.7% | 135, 102, 102 | 112, 102, 103 |

These short runs are a baseline. They do not capture every random event or long-term load.

## Weather on the lake

The lower-right corner shows the current temperature and condition symbol in the selected units and phosphor color. The icon uses the actual local daylight interval even during scene previews. The live readout is hidden for missing reports or readings older than two hours. Weather still shows the age of cached data. The preview label appears at bottom center.

Lake, Canyon and Seattle use the latest condition code and wind. The Weather page always shows the actual report, even while previewing an effect. Press W at the clock to cycle through previews. Combine W with 1–6 to see each effect at different times of day. Press 0 or open Lakeside to cancel both previews. Previews never change the forecast cache.

- The cloud layers drift at different speeds. The east-west wind component affects cloud movement and precipitation. Fog forms low bands over the foothills and lake.
- Rain and drizzle make ripples. Freezing rain uses the rain animation and keeps the ice symbol on Weather. Snow falls at different depths. Storms include rain and a brief distant bolt without a full-screen flash.
- The animation is illustrative. A lightning bolt does not indicate a detected strike. The first storm preview bolt appears after about 1.5 seconds and repeats every 31 seconds.
- No report or a report older than two hours restores the original time-based landscape. Animation pauses when dimmed or outside the clock. The clock, date and prompt are protected from moving pixels.
- For a timed storm preview use `./build/phosphor --weather 4 --seconds 10`. Values 1–6 follow the W sequence and 0 means live.

## Scenes and night mode

The three pixel scenes share the day and night cycle, clock, live weather and optional moon. Lake takes its cue from [Crater Lake, Oregon](https://www.nps.gov/media/webcam/view.htm?id=BAB9400D-C123-A696-F87EB5B6A61F30D6). Wizard Island sits left of center below a snowy caldera rim. The water shifts from cobalt in daylight to deep green at night. Canyon draws inspiration from [Lipan Point on the South Rim](https://www.nps.gov/places/000/lipan-point.htm), with layered cliffs, a juniper and the Colorado River below. Seattle looks across Puget Sound toward the Space Needle, downtown, the Great Wheel and Mount Rainier, with a ferry in the foreground. Rotate Art selects a scene based on the current Unix time divided by the configured interval. Preview keys leave preferences untouched.

The moon uses an offline approximation of lunar elongation. It shows a waxing or waning disk at a fixed position at night. Its placement is decorative and does not track local moonrise or altitude. The four December 2026 test instants come from the [US Naval Observatory phase table](https://aa.usno.navy.mil/api/moon/phases/year?year=2026).

[Photo setup](docs/raspberry-pi.md#local-photos) is optional. The helper opens only nonhidden JPEG and PNG files up to 50 megapixels in the album, skipping symlinks. The SDL worker receives a single 640×360 RGB image over a pipe. No filenames, photo cache or metadata go into the repository. The image remains in memory until replacement or a scene change. Time and weather previews temporarily show the landscape. Photos keep the clock, temperature and optional appointment, with a dark gradient behind the text. Sky animation pauses on photos.

Night Limit follows local time, independently of previews. It can only lower brightness. The start hour is inclusive and the end hour exclusive. Equal hours disable the cap. Motion dimming scales the result further and HDMI sleep still takes priority. Menus retain their normal brightness.

## Settings and persistence

Tab cycles Display, Scenes and System. Press 1, 2 or 3 to jump directly to a page. Up from Units still reaches Location. During ZIP entry, numbers edit the ZIP.

Use Up and Down to select a row. Left and Right adjust the value. Enter cycles forward. Changes take effect immediately and save locally to `$XDG_CONFIG_HOME/phosphor/settings`, falling back to `~/.config/phosphor/settings`. A missing or invalid file loads defaults. A write failure shows SAVE FAILED and leaves edits active for this session.

| Setting | Default | Choices and behavior |
| --- | --- | --- |
| Units | Imperial | Imperial (°F, mph) or Metric (°C, km/h) for Weather |
| Phosphor | Green | Green preserves the landscape colors. Amber and Paperwhite tint the whole display. |
| Clock | 12 hour | 12 or 24 hours, including Today appointments |
| Scanlines | On | On or off |
| Glow | On | On or off |
| Brightness | 100% | 0–100% in 10% steps. Changes pixel intensity. Lakeside stays at least 30% bright so Space can recover a dark clock. |
| Motion | Sleep | Sleep requests HDMI standby. Dim keeps video active. Off or missing GPIO keeps the display awake. Earlier On settings upgrade to Sleep. |
| Idle after | 5 minutes | 1, 5, 10, 15 or 30 minutes since the last key or motion. Applies to the clock only. |
| Idle return | 2 minutes | 30 seconds, 1, 2 or 5 minutes since the last key. Motion never extends a Lakeside session. |
| Reminder | 5 minutes | Off, 1, 5, 10, 15 or 30 minutes. Earlier settings files default to 5 minutes. |
| Next on clock | Off | Show the next timed appointment and title on the clock. Existing settings upgrade with this off. |
| Scene | Lake | Lake, Canyon, Seattle, Rotate Art or Photos |
| Rotate every | 5 minutes | 1, 5, 10, 15, 30 or 60 minutes |
| Moon phase | Off | Show the approximate phase in the night sky |
| Night limit | Off | Off or 10–90% in 10% steps |
| Night start | 10 PM | Local hour |
| Night end | 7 AM | Local hour |
| Animation | On | Off holds the landscapes and weather still. A temporarily previews animation. |
| Hide titles | Off | Show BUSY for every appointment on TODAY and the clock. This does not remove cache data. |
| Pixel shift | Off | Move the clock, date, cursor, conditions and next appointment together by one logical pixel every five minutes, up to two pixels from center. |
| Restore defaults | Confirmation | Enter opens a review. Y resets all preferences except Hide Titles. N, Escape or idle timeout cancels. Location, calendar files and photos are untouched. |
| Location | Unset | US ZIP entry. Lookup requires a connection. |

The command-line flags `--no-scan`, `--no-glow`, `--no-gpio` and `--idle` override the corresponding saved behavior for that run. The first ordinary key when dimmed or sleeping wakes the clock only. A second Space opens the menu.

## Proposed roadmap to 1.0

The goal for 1.0 is a frame that reads clearly across the room, rewards a closer look and runs unattended on the Pi 3. Keep the keyboard controls and offline clock usable with every optional integration disabled.

### 0.7 — Living Landscapes

- Start with a slow Seattle ferry crossing and a trailing wake. Check the clock, weather and appointment overlays before extending animation to other scenes.
- Give Lake jumping fish, shimmering reflections and drifting mist. Add occasional birds to all three scenes. Let Canyon’s condors glide over moving cloud shadows. Try the Great Wheel, window lights and occasional shooting stars if the scenes still feel calm.
- Add an animation switch. Pause motion during sleep and dimming. Compare CPU use and keyboard response with 0.6 on the Pi, including a storm preview.

**Ready when** the three scenes stay legible and responsive on the wall, and turning animation off restores still landscapes.

### 0.8 — Everyday controls

- Make the second Settings page and preview keys easier to discover. Add a confirmed reset that preserves the location, calendar connection and photos.
- Offer a privacy option that shows busy times without appointment titles.
- Check contrast, long labels and clipping at 720p and 1080p. Evaluate subtle pixel shifts for static clock elements.

**Ready when** someone can use the physical keyboard to change scenes, adjust brightness, hide titles, cancel a reset and return to the clock without a manual.

### 0.9 — Unattended operation

[Monitoring](docs/raspberry-pi.md#stability-monitoring) records five-minute health samples and daily reports on the Pi. An isolated Pi instance using the SDL dummy display recovered from a simulated freeze (six-second test watchdog) and a forced process kill. Production uses 30 seconds. Check physical wakes and keyboard responsiveness separately. Keep intentional interruption tests outside the continuous week.

- Freeze features and run the Pi for a full week. Record crashes, memory growth, input lag and missed wakes.
- Test cold power-up with and without Wi-Fi, clock correction after reconnect, stale data and recovery. Check an empty photo folder and an unreadable image.
- Verify the full five-minute idle interval, repeated motion and keyboard wakes, overnight brightness recovery and intentional Ctrl+C exit.

**Ready when** the frame recovers from interruptions without SSH, stale data is clearly identified and any offline timekeeping limits are documented.

### 1.0 — Release

The [Pi installer](docs/raspberry-pi.md#quick-install-on-raspberry-pi) is under development. Local tests simulate package installation, compilation, systemd and heartbeats using temporary home directories and real service templates. Keep the endurance Pi unchanged during the trial.

#### Release checklist

- [x] Prepare the [keyboard guide](docs/clock.md#keyboard), [privacy notes](docs/raspberry-pi.md#privacy), [troubleshooting guide](docs/raspberry-pi.md#troubleshooting), [rollback steps](docs/raspberry-pi.md#upgrade-rollback-and-removal) and [changelog](CHANGELOG.md).
- [x] Review all three landscapes, Weather and Today using sample data. Regenerate the screenshots with `make previews` on macOS.
- [ ] Review seven days of [health reports](docs/raspberry-pi.md#stability-monitoring). Record sampling gaps, service exits, watchdog resets, wake errors and memory trends within each run. Investigate failures before release.
- [ ] On a spare or backed-up Pi image, install as the display user on Raspberry Pi OS Lite 64-bit Trixie. Verify the screen, heartbeat and five-minute sampler. Reboot and confirm startup without login.
- [ ] Upgrade a stock 0.6 installation from a separate checkout. Verify the saved scene, units, calendar connection, location and photos with sample data. Verify failed setup restores the old service and successful setup blocks rollback to 0.x.
- [ ] Reinstall 1.0, verify there is no rollback target, then uninstall. Check that the units are gone and private data remains.
- [ ] Cold boot with and without Wi-Fi. Record clock accuracy before and after reconnecting, cached data labels and recovery. Check fallback for an empty album and an unreadable photo.
- [ ] On the release commit, run `make test` with both optional environments. Repeat the [wall test](#wall-test--offline-clock-and-motion-wake), including the full five-minute sleep interval, physical keyboard and motion wakes, overnight brightness recovery and Ctrl+C exit.
- [ ] Record the tested commit and results. Set `VERSION` to `1.0.0` for publication. Finalize the version in the startup log, About screen, docs and changelog before tagging `v1.0.0`. Retest if the release commit changes.

**Rollback policy** — Reserve plain `MAJOR.MINOR.PATCH` in `VERSION` for published releases. Use a suffix such as `-dev` during development. The installer copies this marker into each build. Keep one previous published release from 1.0.0 onward. For the next release, test 1.0 → 1.1 → 1.0 on hardware. Failed or interrupted setup restores the pre-installation service independently of rollback eligibility.

**After 1.0** revisit additional calendars, OAuth, a multi-day agenda, new landscapes and the hidden game. Keep these ideas in the backlog without making them release requirements.

## Follow-up backlog

### Settings and display

- [x] Night mode with scheduled evening brightness and automatic morning recovery, independent of motion dimming.
- [x] Add optional pixel shift. Checked all 16 positions with sample data. Tested 32 simulated keypresses and inspected margins on the Pi using SDL software output at 720p and 1080p. Live HDMI remains 720p.
- [x] Restore defaults with confirmation. Reset preferences while preserving personal data and calendar connections.
- [ ] Week start on Sunday or Monday if a multi-day view returns. Keep Today as the default.
- [x] Verify HDMI standby and software dim fallback selection.

### Data and interaction

- [x] Verify a live Google Calendar on the Pi and pick up a newly added invite.
- [x] Hide appointment titles on TODAY and the clock.
- [ ] Consider multiple calendars and OAuth for accounts without a private iCal address.
- [x] Rotate personal photographs and original pixel scenes.
- [ ] Add an original game behind a secret command. Pause on keyboard inactivity and keep motion from interrupting play.

### Hardware and startup

- [ ] Check wall readability, calibration, physical selection keys and Escape navigation. Test a full five-minute quiet interval and motion wake.
- [ ] Check physical keyboard response on the Pi and verify the desktop SDL window on the Mac. See the [Pi performance check](#pi-3-performance-check) for the synthetic comparison.
- [x] Enable the user service and verify automatic restart after a forced process failure. Verify cache retention during simulated connection failures and successful live updates afterward.
- [x] Verify automatic startup after a reboot. The service started at 37 seconds, presented Lake at 1280×720 and 60 Hz at 42 seconds and refreshed weather before the first SSH login at 51 seconds. No service restarts were needed.
- [ ] Verify a cold power cycle and check the time after offline boot.
