# PHOSPHOR

A keyboard-driven picture frame for the Raspberry Pi. The clock works offline and the landscape changes throughout the day.

## Lakeside 0.9

The clock draws a 640×360 landscape and scales it to the display. The sun travels behind the digits and reflects on the lake. The star field stays fixed at night. Sunrise and sunset are calculated offline after the first location lookup.

Press **Space** to open Lakeside. Use arrows and Enter or type **WEATHER**, **TODAY**, **SETTINGS** or **ABOUT**. Escape goes back one level. Today shows a [read-only Google Calendar](#google-calendar). The clock shows the latest temperature and weather symbol in the lower-right corner. Weather shows current conditions, a three-day outlook and local sunrise and sunset.

Press **Tab** at the Lakeside menu for a list of clock keys. Escape returns to the menu.

In **Settings**, press **Tab** to cycle pages or jump directly with **1–3**. Up and Down select a row. Left, Right or Enter adjust the value. Settings save on edit.

| Key | Page | Common adjustments |
| --- | --- | --- |
| 1 | Display | Units, clock format, brightness, phosphor color and optional pixel shift |
| 2 | Scenes | Landscape, rotation, animation, moon and night brightness |
| 3 | System | Motion, idle timers, calendar privacy, reset and location |

**Pixel Shift** moves the clock and its readouts one logical pixel every five minutes. The landscape stays put. This option is off by default.

To reset preferences, choose **System → Restore Defaults**, press **Enter** to review, then **Y** to confirm. **N** or **Escape** cancels. Your location, calendar connection, photos and Hide Titles choice are preserved. See [settings and persistence](PROJECT.md#settings-and-persistence) for defaults and storage.

## Sound Rescue playtest

At the clock press **Space**, type **RESCUE**, then press **Enter**. For a windowed desktop session, run `make build/phosphor` followed by `./build/phosphor --window --no-gpio --rescue`.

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

Run `make photos` on the display machine to create an isolated Pillow environment and the album directory. This requires Python 3 with venv support. Place JPEG or PNG files directly in `~/Pictures/PHOSPHOR/` on that machine. Keep `photos.py` beside `weather.py`. Select **Photos** in Settings. Only put pictures in this folder that you want visible on the display.

The helper reads files locally in filename order, applies orientation and center-crops to 16:9. It skips unsupported and unreadable files. Missing or empty albums fall back to Lake and retry after 30 seconds. See [scene details](PROJECT.md#scenes-and-night-mode).

## Google Calendar

Run `make calendar` once on the display computer to install the optional Python packages in `build/calendar-env`. On Debian this requires `python3-venv`. Keep `agenda.py` beside `weather.py`.

In Google Calendar on a computer, open **Settings → Settings for my calendars → your calendar → Integrate calendar**. Copy the [Secret address in iCal format](https://support.google.com/calendar/answer/37648?hl=en). Keep it private. Anyone with this address can read the calendar. Some managed accounts disable this option.

**Arcade scoring** awards 100 points per person who reaches shelter, plus one point per second showing on their timer when caught. Untimed pickups earn the base points. Deliver everyone from a wreck, raft, fishing boat or ferry for another 250 points, even across multiple trips. Your score carries over between rounds.

Press **Tab** on mode selection or the shift summary to see the local top five. When you qualify, type three letters, use **Backspace** to edit, then **Enter** to save or **Esc** to skip. Scores live beside the clock settings in `rescue-scores`. Earlier entries win ties.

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

## Build and run

Use a C++17 compiler, Make, pkg-config, SDL3 development libraries and Python 3.9+ with system time zone data. Keep `weather.py` in the project root, one directory above the executable. On a Raspberry Pi with access to the display and input devices, run the following from the console.

```sh
make
SDL_VIDEO_DRIVER=kmsdrm ./build/phosphor
```

For a desktop preview with a five-second idle timer, run `./build/phosphor --window --simulate --idle 5`.

At the clock, press **1–6** to preview dawn through night, **W** to cycle through [weather effects](PROJECT.md#weather-on-the-lake), **0** for live time and weather, **G** for display calibration and **Ctrl+C** to exit. Escape stays on the clock. The default motion input is BCM 17, active high. The clock stays bright if GPIO is unavailable.

## Standalone Pi

Install `libsystemd-dev` for the service watchdog and `libdrm-dev` for HDMI standby before building. Rebuild with `make -B build/phosphor` after adding either package. Without it, idle sleep falls back to dimming. Settings → Motion selects Sleep, Dim or Off. Idle after defaults to five minutes. Motion or the first key wakes the clock.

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

Run these commands in `~/phosphor` on the Pi.

```sh
python3 health.py report                 # rolling 24 hours
python3 health.py report --hours 168     # rolling week
python3 health.py events                 # timestamped events, last 24 hours
systemctl --user list-timers phosphor-health.timer
journalctl _SYSTEMD_USER_UNIT=phosphor.service -b
```

Private files under `~/.local/state/phosphor-health/` cover the current UTC day and 13 preceding days. Each file number counts UTC days since the Unix epoch. The timer prunes older files and updates daily summaries. Events include service exit reasons, helper errors, dim and wake requests, HDMI failures and loop delays over one second. Exception messages remain in the journal. The persistent log holds event codes and numeric details without calendar entries, URLs or photo paths. Motion-related timestamps can reveal occupancy.

CPU is the service average between samples from the same invocation (100% per core). RSS measures the main process. The first sample has no CPU interval. Compare memory within a single run. Check gaps against the five-minute cadence and the actual start time. The restart counter can reset on a manual restart or reboot. A successful HDMI command cannot confirm the panel lit up.

## Tests

Run `make test` with a C++17 compiler, Make and Python 3.9+. This checks night scheduling, lunar phases and landscape rendering. Run `make photos` first to include the photo tests. With the optional calendar environment installed, this also tests recurrence, date boundaries and offline access. Weather tests use fixtures and simulated network failures. This checks scene selection, daylight motion, clock layering, repeatable rendering and simulated wake behavior without SDL or a Pi. It also tests menu navigation, preferences and idle return, and writes scene and page previews under `build/`.

See [the project plan](PROJECT.md) for options, hardware checks and the [follow-up backlog](PROJECT.md#follow-up-backlog).
