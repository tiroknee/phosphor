# PHOSPHOR CLOCK

**[Try it now](https://tiroknee.github.io/phosphor/)** · [Download for Mac or Windows (ZIP)](https://tiroknee.github.io/phosphor/PHOSPHOR.zip) · [MIT License](LICENSE)

A Raspberry Pi clock and picture frame with the green glow of an early home computer. Watch a ferry cross Puget Sound, check the forecast or press **Space** to see what’s on today.

To use the clock offline, unzip the download and open `PHOSPHOR.html`. You can also choose **Download offline clock** in the [browser preview](https://tiroknee.github.io/phosphor/) to save the HTML file directly. No installation is needed.

Press **Space** or click **Menu** to explore Weather, Today, Settings and About. Choose **Sound Rescue** or type **RESCUE** and press **Enter**. Pick **1** for Free Play or **2** for Arcade, then press **Enter**. Hold **W** to lift off, **A** to fly west and **Space** to lower the basket. [See all flight controls](#sound-rescue-playtest).

The browser runs the Pi’s clock, menus and game with sample weather and calendar events. Settings and high scores stay in your browser when storage is available. Choose **Photo** to try one local image for the current session. Live services, location lookup and motion sensing require the Pi setup.

![Seattle at dusk with the Space Needle, Mount Rainier and a ferry on Puget Sound](docs/previews/seattle.png)

[Install](#quick-install-on-raspberry-pi) · [Keyboard](#keyboard) · [Privacy](#privacy) · [Troubleshooting](#troubleshooting) · [Changelog](CHANGELOG.md)

| Lake at dawn | Canyon at noon |
| :---: | :---: |
| ![Sunrise over Wizard Island and Crater Lake](docs/previews/lake.png) | ![River winding through sunlit canyon walls](docs/previews/canyon.png) |
| **Weather** | **Today** |
| ![Sample forecast with temperature, wind and daylight times](docs/previews/weather.png) | ![Sample day with coffee and an Apple II club meeting](docs/previews/today.png) |

These 640×360 previews come from the display renderer with sample data. The clock and landscapes work offline. Weather, Google Calendar, local photos and motion wake are optional.

## Quick install on Raspberry Pi

The 1.0 installer is in local testing. Hardware validation is pending. Use Raspberry Pi OS Lite 64-bit (Debian 13, Trixie), a connected HDMI display and the normal display account with graphics and input access. Start from a checkout containing `install.py`. Exit any manually launched copy with Ctrl+C. An existing systemd service can keep running during the build.

```sh
python3 install.py
```

Run this from the checkout as the display user. Setup uses sudo for missing Debian packages, downloads the calendar and photo dependencies into private Python environments, and creates the local photo folder. It enables login lingering for this account, which also allows its other enabled user services to run after logout. The installer waits for two heartbeat advances from the same display process and checks the health sampler before reporting success. Confirm the picture on the monitor.

The app runs from a private release under `~/.local/share/phosphor/`. The [manual setup](#standalone-pi) is a separate installation method. Skip the manual build, unit installation and optional `make` steps for an installer-managed system. For the calendar and weather commands below, first enter the running release folder in a separate shell.

```sh
cd "$(systemctl --user show phosphor -p WorkingDirectory --value)"
```

### Upgrade, rollback and removal

Run these commands from the source checkout. When upgrading a manual installation, use a separate checkout and keep the original files intact until setup succeeds. If setup fails, the installer attempts to restore the working service, even on 0.x.

**1.0.0 is the first supported rollback target.** You can migrate from 0.x to 1.0. After a successful migration, rollback to 0.x is unavailable. A later upgrade from 1.0 to 1.1 keeps 1.0 as the single rollback option. Development builds and release candidates never become rollback targets.

| Command | Effect |
| --- | --- |
| `python3 install.py` | Build the checked-out version and switch services. Keep one eligible previous release. |
| `python3 install.py rollback` | Restore the previous published release and its service states. |
| `python3 install.py recover` | Restore the saved service configuration after an interrupted operation. |
| `python3 install.py uninstall` | Remove managed services and managed releases, including the rollback copy. |

Setup leaves preferences, location, calendar credentials and caches in `~/.config/phosphor/`, pictures in `~/Pictures/PHOSPHOR/` and health history in `~/.local/state/phosphor-health/`. Back up settings privately before upgrading. Rollback leaves current data in place, so older software may ignore newer preferences. Uninstall also leaves the source checkout, system packages and lingering in place. Disable lingering only if it was previously off and no other service needs it.

For a failed startup, inspect `journalctl _SYSTEMD_USER_UNIT=phosphor.service -b`. Custom units and overrides require manual review.

## Lakeside 1.0 RC2

The clock draws a 640×360 landscape and scales it to the display. The sun travels behind the digits and reflects on the lake. The star field stays fixed at night. Sunrise and sunset are calculated offline after the first location lookup.

### Keyboard

Press **Space** at the clock to open Lakeside. Select a command with the arrows or type **WEATHER**, **TODAY**, **SETTINGS** or **ABOUT**, then press **Enter**. **Escape** goes back one level and leaves the clock running.

| Where | Keys | Action |
| --- | --- | --- |
| Clock | **1** through **6** | Preview dawn, morning, noon, afternoon, dusk and night |
| Clock | **P**, **A**, **M**, **W** | Cycle landscapes, preview animation, toggle the moon or cycle weather |
| Clock | **RESCUE**, then **Enter** | Open Sound Rescue mode selection |
| Clock | **G** | Toggle the calibration grid |
| Clock | **0** | Clear previews and return to live time |
| Menu | **Tab** | Show clock shortcuts |
| Today | **← →**, **↑ ↓**, **T**, **R** | Change day, scroll, return to today or refresh |
| Anywhere | **Ctrl+C** | Exit to the console |

In **Settings**, press **Tab** to cycle pages or jump directly with **1–3**. Up and Down select a row. Left, Right or Enter adjust the value. Settings save on edit.

| Key | Page | Common adjustments |
| --- | --- | --- |
| 1 | Display | Units, clock format, brightness, phosphor color and optional pixel shift |
| 2 | Scenes | Landscape, rotation, animation, moon and night brightness |
| 3 | System | Motion, idle timers, calendar privacy, reset and location |

**Pixel Shift** moves the clock and its readouts one logical pixel every five minutes. The landscape stays put. This option is off by default.

To reset preferences, choose **System → Restore Defaults**, press **Enter** to review, then **Y** to confirm. **N** or **Escape** cancels. Your location, calendar connection, photos and Hide Titles choice are preserved. See [settings and persistence](PROJECT.md#settings-and-persistence) for defaults and storage.

## Sound Rescue playtest

At the clock’s blinking **>** prompt, type **RESCUE** and press **Enter**. Incorrect entries shake briefly and clear. **Backspace** edits the command and **Esc** cancels it. The prompt clears after 10 seconds of inactivity. The same command also works from the **Space** menu. For a windowed desktop session, run `make build/phosphor` followed by `./build/phosphor --window --no-gpio --rescue`.

Choose **1 Free Play** or **2 Arcade** with the number keys or **W/S**, then press **Enter**. Free Play lets you practice without crashes or countdowns. In Arcade, one crash or three lost survivors ends your shift. Only people who reach a hospital count as saved.

**Arcade scoring** awards 100 points per person who reaches shelter, plus one point per second showing on their timer when caught. Untimed pickups earn the base points. Deliver everyone from a wreck, raft, fishing boat or ferry for another 250 points, even across multiple trips. Your score carries over between rounds. Night levels (5, 11, 17 and so on) add **25%** to all points earned that level, including time, group and perfect-rescue bonuses. Lighting previews never change scoring.

**Arcade levels** begin with the original route. Level 2 randomizes rescue sites. Bird traffic increases at Levels 3 and 9. Level 7 allows three simultaneous emergencies. Level 8 puts one swimmer near the ferry, and Level 13 adds a swimmer on the other side. Twilight, night and sunrise retain the previous level’s challenges without adding new ones.

Each Arcade level has its own sky. Daylight, late afternoon, sunset, twilight, night and sunrise repeat every six levels. In low light, an automatic searchlight follows the swinging basket. At night, sweep it across the water and decks to spot survivors. Waving arms, ripples and distress warnings are barely visible outside the beam. Watch for blinking navigation lights, lit hospital pads and glowing distress flares. Free Play starts with its original clear dusk sky.

**Arcade weather** starts clear, with rain on Level 2 and eastward wind on Level 3. Starting at Level 7, the three brighter stages cycle through calm fog, rain blowing west and a thunderstorm blowing east. Twilight, night and sunrise stay clear. The forecast appears between levels. Weather is simulated locally.

Wind pushes the helicopter and basket, adds chop to the water and slants the rain in the direction shown on the HUD. Tap the opposite movement key to correct drift. Fog always has calm air. Flares glow through the fog without revealing nearby people or vessels. Lightning briefly lights the scene without damaging the helicopter.

For lighting tests after starting either mode, press **1–6** for the six skies in level order. **5** selects night. **V** cycles through clear skies, rain, eastward wind, calm fog, westward rain and an eastward thunderstorm. Weather previews affect flight. **0** restores both lighting and weather defaults. These keys also work while paused. A new level or run clears the preview.

**LEFT** counts people still waiting for pickup. When all 24 are accounted for and the last passenger reaches shelter, **Shift Complete** shows your results. Saving all 24 earns **1,000 extra points**. Press **Enter** to continue from the nearest hospital with one loss forgiven, or **Esc** to finish the run and enter a qualifying score.

Press **Tab** on mode selection or the end-of-run summary to see the local top five. When you qualify, type three letters, use **Backspace** to edit, then **Enter** to save or **Esc** to skip. Scores live beside the clock settings in `rescue-scores`. Earlier entries win ties.

Fly high until **SCOUTING** appears in Arcade to pass over survivors without starting new timers. A rescue activates when you fly within 160 pixels horizontally of a survivor and at most 180 pixels above the water. Flares and sinking still start on sight. Up to two emergencies can be active at once (three from Level 7). Each group counts as one. Others wait until you’re in range with a free slot. Swimmers have **60 seconds**, raft occupants **120 seconds** and the burning boat crew **90 seconds**. Ferry passengers get **60 seconds** once the deck goes underwater.

The HUD shows the shortest running timer per group. Survivors wave faster at 30 seconds and a warning flashes above them in the last 10. Timers keep running offscreen and during unloading. Catching someone stops their countdown. Anyone who falls out of the basket gets a fresh 60 seconds when they resurface. Falling out and drowning give nobody else extra time.

**Hope** triggers when a rider boards the helicopter. Everyone with a running countdown within 160 horizontal pixels of the cabin gets 15 extra seconds, even across different rescues. Swimmers can stack Hope up to 90 seconds. A floating green number shows the time gained.

In Arcade, keep the helicopter clear of the water and rescue vessels. The Agate Pass Bridge, distant buildings and cargo ship are scenery. You can fly in front of the bridge at any altitude. The basket can safely enter the water. To land, retract the basket, center over **H**, stop moving sideways and tap **S**. If you see **SLOW DOWN**, release the controls before touchdown. A hard landing or striking the hospital ends the shift.

Watch for bright gulls flying low and V formations of geese higher up. They always enter from offscreen and keep crossing the map even when you fly out of sight. In **Arcade**, change altitude to avoid a bird strike. Only the helicopter is vulnerable. In **Free Play**, birds scatter and regroup, so you can turn around and follow them.

Lift off with **W**. Fly west with **A**, east with **D**, and descend with **S**. Hold either **Shift** key while flying horizontally for extra speed and a steeper forward lean. Release the movement keys to coast into a hover. Hold **Space** to lower the basket near a waving swimmer. Release it to reel them in. Sudden changes in speed swing the basket.

With someone on the line, fly at normal speed in one direction for a second before holding **Shift**. The **STEADY** prompt means you can boost in that direction. Boosting too soon or reversing abruptly, even at normal speed, can fling the rider off. Coast to a hover before turning. Watch for the splash and give them a second to resurface at their new spot. You can pick them up again without penalty. Once the **ABOARD** count rises, both boosting and reversing are safe.

The twelve-screen route compresses the trip from Seattle past Discovery Park, across Puget Sound to Eagle Harbor, then north along Bainbridge Island through Agate Pass to Suquamish. Watch for orcas offshore. On the first level, look for the burning fishing boat near the bridge.

Carry up to six people. Deliver them to one of the two hospitals, **Seattle** in the east or **Suquamish** in the west. Eagle Harbor is a scenic stop with no helipad. The display points toward the nearest station. Fly above the rooftop, slow down over **H** and descend with **S** to unload. Passengers run to the rooftop shelter one at a time. Each counts as saved when they reach the door. Takeoff unlocks when everyone is safe. Free Play automatically repeats the original round after all 24 people reach shelter.

Fly west from Seattle to find ten solo swimmers and four group rescues. Look for waving arms and watch the prompts below the water.

In both modes, occupied rafts, fishing boats and ferries signal with a flare when visible, repeating every 14 seconds while people wait on deck. Flares are harmless. The fishing boat keeps sinking offscreen. In Arcade, crew members keep their remaining time when they jump. Their timers pause until they resurface.

| Rescue | People | Approach |
| --- | ---: | --- |
| Capsized sailboat | 2 | Check the water on both sides of the overturned hull. |
| Drifting raft | 2 | Center the basket on one rider as the raft drifts by. |
| Burning fishing boat | 2 | Match the boat’s speed or hover near a turning point. After 30 seconds in play from first sight, the boat stops and the remaining crew jump from opposite sides. The boat sinks by 40 seconds. You can still rescue both swimmers for the group bonus. |
| Sinking ferry | 8 | The ferry sinks over 60 seconds of play from first sight, even offscreen. At 45 seconds the deck goes underwater. Remaining passengers float where they were and can still be rescued. |

**Esc** pauses. Losing window focus or leaving the controls idle for a minute also pauses play. Press **Enter** to resume a paused flight or retry after a shift ends. From either screen, **M** ends the current shift and opens mode selection. **Esc** returns to the clock.

## Living landscapes

At the clock, press **P** to choose a landscape for preview, then **A** for a 21-second animation preview. Birds cross all three skies. On Lake, a fish jumps about two seconds after you press **A**. Try **6** for night and **W** for weather. **0** returns to live mode.

In normal use, flocks and fish appear at irregular intervals. Seattle has a ferry crossing, a turning Great Wheel and changing window lights. Lake has moving reflections and mist. Canyon has gliding condors and traveling shadows. Watch for occasional shooting stars on clear nights.

**Settings → Animation** on page 2 turns landscape and weather motion on or off. Motion pauses while the display is dimmed or asleep. Photos stay still. Animation and the **Motion** sensor setting are independent.

## Scenes and night mode

At the clock, press **P** to cycle through Canyon, Seattle and Lake. Lake is inspired by Crater Lake and Wizard Island in Oregon. Press **M** to toggle a preview of the current moon phase. Try **6** for night. **0** or **Space** clears previews without saving them.

For persistent changes, open **Settings** and press **2**. Select **Scene** to choose one landscape, Rotate Art or Photos. **Rotate Every** defaults to five minutes. **Moon Phase** is off by default.

**Night Limit** caps clock brightness between **Night Start** and **Night End** in local time. Choose 30% for a dimmer clock from 10 PM to 7 AM with the default hours. Leave the limit off to use normal brightness throughout the day.

### Local photos

For manual builds, run `make photos` on the display machine to create an isolated Pillow environment and the album directory. This requires Python 3 with venv support. Place JPEG or PNG files directly in `~/Pictures/PHOSPHOR/` on that machine. Keep `photos.py` beside `weather.py`. Select **Photos** in Settings. Only put pictures in this folder that you want visible on the display.

The helper reads files locally in filename order, applies orientation and center-crops to 16:9. It skips unsupported and unreadable files. Missing or empty albums fall back to Lake and retry after 30 seconds. See [scene details](PROJECT.md#scenes-and-night-mode).

## Google Calendar

For manual builds, run `make calendar` once on the display computer to install the optional Python packages in `build/calendar-env`. On Debian this requires `python3-venv`. Keep `agenda.py` beside `weather.py`.

In Google Calendar on a computer, open **Settings → Settings for my calendars → your calendar → Integrate calendar**. Copy the [Secret address in iCal format](https://support.google.com/calendar/answer/37648?hl=en). Keep it private. Anyone with this address can read the calendar. Some managed accounts disable this option.

From the project folder on the display computer, run the following and paste the address at the hidden prompt.

```sh
build/calendar-env/bin/python -B agenda.py --connect
```

Open **TODAY**. Left and Right change the day, Up and Down scroll, **T** returns to today and **R** refreshes immediately. The footer shows the last successful sync age. Finished events dim and **NEXT** marks the next timed appointment.

Enable **Settings → System → Hide Titles** to show **BUSY** in place of names on TODAY and the clock. Times remain visible. This affects the display only. The local agenda cache still contains shortened titles.

**System → Next on Clock** shows the next appointment on the clock. Both switches default to off.
See [Today](PROJECT.md#today) for cache details. To remove the local address and appointments, run `build/calendar-env/bin/python -B agenda.py --disconnect`. Reset a leaked address in Google Calendar.

## Location

Open **Settings**, press **Up** from Units to reach Location, then **Enter**. Type a five-digit US ZIP code and press **Enter** again. Escape cancels. For a US city, run `python3 weather.py --location "City, State"` with the full state name before launching. See [weather and daylight](PROJECT.md#weather-and-daylight) for privacy, refresh and fallback behavior.

Weather and place search use [Open-Meteo](https://open-meteo.com/) and [GeoNames](https://www.geonames.org/) data under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). PHOSPHOR converts units and summarizes conditions for the pixel display.

## Privacy

- **Calendar** — The secret iCal address grants read access. Keep it out of screenshots and support requests. **Hide Titles** masks the display. The local cache still contains shortened titles. [Disconnect or reset access](#google-calendar) before giving away the frame.
- **Weather** — Open-Meteo receives your ZIP or city during lookup, then rounded coordinates and the time zone for forecasts. [Location details](PROJECT.md#weather-and-daylight)
- **Photos** — The decoder reads the local album. Anyone near the frame can see the pictures.
- **Logs** — Wake times and motion messages can reveal when someone is nearby. Review logs before sharing them. Uninstall preserves private files.

## Troubleshooting

| Symptom | First check |
| --- | --- |
| Console appears after Ctrl+C | Run `systemctl --user start phosphor` as the display user. A clean exit suppresses automatic restart. |
| Screen is blank | Press a key to wake it. Check `systemctl --user status phosphor` over SSH and look for HDMI errors in the [journal](#stability-monitoring). |
| Edges are cut off | Press **G** at the clock. Check all four borders and the circles, then adjust the monitor’s scaling. Press **G** again to exit. |
| Display stays bright | Check **Settings → System → Motion** and the journal for BCM 17 availability. The clock stays visible when the input is unavailable. |
| Wrong time after an offline boot | Check `date` and `timedatectl status` on the Pi. Reconnect for time sync. Check the saved location if only PHOSPHOR shows the wrong zone. |
| Weather says CACHED | Check connectivity and the location. Failed requests retry after five minutes. Data older than two hours also gets this label. |
| Missing appointment | Press **T**, then **R** on Today. Check the sync age and confirm the event belongs to the connected calendar. |
| Lake appears instead of photos | Check for readable JPEG or PNG files directly in `~/Pictures/PHOSPHOR/`. The frame retries after 30 seconds. |

## Build and run

Use a C++17 compiler, Make, pkg-config, SDL3 development libraries and Python 3.9+ with system time zone data. Keep `weather.py` in the project root, one directory above the executable. On a Raspberry Pi with access to the display and input devices, run the following from the console.

```sh
make
SDL_VIDEO_DRIVER=kmsdrm ./build/phosphor
```

For a desktop preview with a five-second idle timer, run `./build/phosphor --window --simulate --idle 5`.

At the clock, press **1–6** to preview dawn through night, **W** to cycle through [weather effects](PROJECT.md#weather-on-the-lake), **0** for live time and weather, **G** for display calibration and **Ctrl+C** to exit. Escape stays on the clock. The default motion input is BCM 17, active high. The clock stays bright if GPIO is unavailable.

## Standalone Pi

Install `libsystemd-dev` for the service watchdog and `libdrm-dev` for HDMI standby before building. Rebuild with `make -B build/phosphor` after adding either package. Without DRM support, idle sleep falls back to dimming. Settings → Motion selects Sleep, Dim or Off. Idle after defaults to five minutes. Motion or the first key wakes the clock.

Build in `~/phosphor` as the display user with access to the graphics, input and GPIO devices. Exit the manual copy first. Run these commands from that folder to enable startup without a login. Lingering also keeps this account’s other enabled user services available after logout.

```sh
mkdir -p ~/.config/systemd/user
install -m 644 phosphor.service phosphor-health.service phosphor-health.timer ~/.config/systemd/user/
systemctl --user daemon-reload
loginctl enable-linger "$USER"
systemctl --user enable --now phosphor.service phosphor-health.timer
```

The service retries failures after five seconds. Ctrl+C from any page exits cleanly until the next boot or `systemctl --user start phosphor`. Use `systemctl --user status phosphor` for status and `journalctl _SYSTEMD_USER_UNIT=phosphor.service -b` for logs. After rebuilding, run `systemctl --user restart phosphor`.

To return to manual operation, use `systemctl --user disable --now phosphor phosphor-health.timer`. If no other service needs lingering and it was previously off, run `loginctl disable-linger "$USER"`.

## Stability monitoring

The main loop sends a heartbeat every ten seconds, including during standby. After 30 seconds without one, systemd kills the process and retries after five seconds. A clean Ctrl+C exit stays stopped. The independent timer continues sampling every five minutes.

Run these commands as the display user on the Pi.

```sh
cd "$(systemctl --user show phosphor -p WorkingDirectory --value)"
python3 health.py report                 # rolling 24 hours
python3 health.py report --hours 168     # rolling week
python3 health.py events                 # timestamped events, last 24 hours
systemctl --user list-timers phosphor-health.timer
journalctl _SYSTEMD_USER_UNIT=phosphor.service -b
```

Private files under `~/.local/state/phosphor-health/` cover the current UTC day and 13 preceding days. Each file number counts UTC days since the Unix epoch. The timer prunes older files and finalizes each UTC day on the next sample, including the gap after the last check. Events include service exit reasons, helper errors, dim and wake requests, HDMI failures and loop delays over one second. Exception messages remain in the journal. The persistent log holds event codes and numeric details without calendar entries, URLs or photo paths. Motion-related timestamps can reveal occupancy.

CPU is the service average between samples from the same invocation (100% per core). RSS measures the main process. The first sample has no CPU interval. Compare memory within a single run. Check gaps against the five-minute cadence and the actual start time. The restart counter can reset on a manual restart or reboot. A successful HDMI command cannot confirm the panel lit up.

## Source layout

The native and browser builds share one [application controller](src/core/controller.hpp). Each host passes in elapsed time, key events and the wall clock. The controller advances the simulation and returns a 640×360 frame, cursor, brightness and time until the next update. A host can reuse the previous frame while only the cursor changes.

| Directory | Responsibilities |
| --- | --- |
| [src/core](src/core/) | Controller, menus, landscapes, effects, data models and Sound Rescue |
| [src/native](src/native/) | SDL window and input, Pi hardware, watchdog and background workers |
| [web](web/) | WebAssembly bindings, browser controls and storage, sample data and browser tests |
| [tests](tests/) | C++ and Python suites, including controller checks shared with WebAssembly |
| [lab](lab/) | Disposable Pi 3B emulator and experiments |
| [docs](docs/) | Published clock, screenshots and concept art |

Keep behavior shared by both hosts in the controller or the relevant core module. Keep device operations and browser APIs in the host adapters. Python helpers, installer and service units remain at the root so existing launch commands and release paths stay valid. Build outputs in `build/` and the generated Pages files `docs/index.html` and `docs/PHOSPHOR.zip` are ignored by Git.

## Tests

Run `make test-pi3` for a disposable Raspberry Pi OS Lite guest on your Mac. The [Pi 3B lab guide](lab/README.md) covers setup, test coverage and the serial log.

From the source checkout, run `make test` with a C++17 compiler, Make and Python 3.9+. Run `make calendar` and `make photos` first to include both optional suites. Tests cover rendering, navigation, preferences, simulated wake, weather, health reporting and installer behavior. Installer tests simulate the Pi’s package manager and services.

On macOS, `make previews` runs the renderer tests and exports the five sample screens to `docs/previews/` using `sips`. It uses fixture data and requires no live accounts.

See [the project plan](PROJECT.md) for options, hardware checks and the [follow-up backlog](PROJECT.md#follow-up-backlog).

### Rebuild the browser clock

With Emscripten 4.0.15 activated, run `make test-web-controller` to run shared assertions natively and under Node and compare six fixed frames byte for byte (three landscapes at dusk, menu, mode selection and Free Play). Then run `make web` and open `docs/index.html`. The file embeds the WebAssembly renderer and needs no server. Edit `web/clock.cpp` and `web/shell.html`, then regenerate the HTML after changes to the preview or shared renderer.

With Playwright and its Chromium and WebKit browsers installed, run `node web/test.cjs` to exercise the offline file, or pass a URL to test a hosted build.

### Automatic publishing

[GitHub Actions](https://github.com/tiroknee/phosphor/actions/workflows/pages.yml) runs the native and Python tests, checks native and WebAssembly parity, builds the clock and exercises it in Chromium and WebKit on pull requests and pushes to `main`. The optional Python photo and calendar environments are only tested when installed.

After all checks pass on `main`, the workflow publishes `docs/` to GitHub Pages with the freshly built clock and a ZIP of that same HTML file. A failed check leaves the previous site live. Commit source changes only. To rebuild without a new commit, choose **Run workflow** on `main`.
