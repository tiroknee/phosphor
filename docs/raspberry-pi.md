# PHOSPHOR on Raspberry Pi

[Install](#quick-install-on-raspberry-pi) · [Upgrade or remove](#upgrade-rollback-and-removal) · [Photos](#local-photos) · [Calendar](#google-calendar) · [Weather](#location) · [Privacy](#privacy) · [Troubleshooting](#troubleshooting)

## Quick install on Raspberry Pi

The 1.0 installer is still in testing. Hardware validation is pending.

1. Connect an HDMI display to a Pi running Raspberry Pi OS Lite 64-bit (Debian 13, Trixie). Sign in as the display user with graphics and input access.
2. Clone the repository or extract the [source ZIP](https://github.com/tiroknee/phosphor/archive/refs/heads/main.zip). Open a terminal in the folder containing `install.py`.
3. Exit any manually launched copy with **Ctrl+C**. An existing systemd service can keep running during the build.
4. Run the installer as the display user.

```sh
python3 install.py
```

Setup uses sudo for missing Debian packages, downloads the calendar and photo dependencies into private Python environments, and creates the local photo folder. It enables login lingering for this account, which also allows its other enabled user services to run after logout. The installer waits for two heartbeat advances from the same display process and checks the health sampler before reporting success. Confirm the picture on the monitor.

Once the clock appears, press **Space** for the [menu and settings](clock.md#keyboard).

## Optional features

The app runs from a private release under `~/.local/share/phosphor/`. The [manual setup](#manual-setup) is a separate installation method. Skip the manual build, unit installation and optional `make` steps for an installer-managed system. For the calendar and weather commands below, first enter the running release folder in a separate shell.

```sh
cd "$(systemctl --user show phosphor -p WorkingDirectory --value)"
```

### Local photos

For manual builds, run `make photos` on the display machine to create an isolated Pillow environment and the album directory. This requires Python 3 with venv support. Place JPEG or PNG files directly in `~/Pictures/PHOSPHOR/` on that machine. Keep `photos.py` beside `weather.py`. Select **Photos** in Settings. Only put pictures in this folder that you want visible on the display.

The helper reads files locally in filename order, applies orientation and center-crops to 16:9. It skips unsupported and unreadable files. Missing or empty albums fall back to Lake and retry after 30 seconds. See [scene details](../PROJECT.md#scenes-and-night-mode).

### Google Calendar

For manual builds, run `make calendar` once on the display computer to install the optional Python packages in `build/calendar-env`. On Debian this requires `python3-venv`. Keep `agenda.py` beside `weather.py`.

In Google Calendar on a computer, open **Settings → Settings for my calendars → your calendar → Integrate calendar**. Copy the [Secret address in iCal format](https://support.google.com/calendar/answer/37648?hl=en). Keep it private. Anyone with this address can read the calendar. Some managed accounts disable this option.

From the running release folder (or your project folder for a manual build), run the following and paste the address at the hidden prompt.

```sh
build/calendar-env/bin/python -B agenda.py --connect
```

Open **TODAY**. Left and Right change the day, Up and Down scroll, **T** returns to today and **R** refreshes immediately. The footer shows the last successful sync age. Finished events dim and **NEXT** marks the next timed appointment.

Enable **Settings → System → Hide Titles** to show **BUSY** in place of names on TODAY and the clock. Times remain visible. This affects the display only. The local agenda cache still contains shortened titles.

**System → Next on Clock** shows the next appointment on the clock. Both switches default to off.
See [Today](../PROJECT.md#today) for cache details. To remove the local address and appointments, run `build/calendar-env/bin/python -B agenda.py --disconnect`. Reset a leaked address in Google Calendar.

### Location

Open **Settings**, press **Up** from Units to reach Location, then **Enter**. Type a five-digit US ZIP code and press **Enter** again. Escape cancels. For a US city, run `python3 weather.py --location "City, State"` with the full state name before launching. See [weather and daylight](../PROJECT.md#weather-and-daylight) for privacy, refresh and fallback behavior.

Weather and place search use [Open-Meteo](https://open-meteo.com/) and [GeoNames](https://www.geonames.org/) data under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). PHOSPHOR converts units and summarizes conditions for the pixel display.

## Privacy

- **Calendar** — The secret iCal address grants read access. Keep it out of screenshots and support requests. **Hide Titles** masks the display. The local cache still contains shortened titles. [Disconnect or reset access](#google-calendar) before giving away the frame.
- **Weather** — Open-Meteo receives your ZIP or city during lookup, then rounded coordinates and the time zone for forecasts. [Location details](../PROJECT.md#weather-and-daylight)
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

## Upgrade, rollback and removal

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

## Manual setup

Use this alternative only if you want to manage the build and services yourself. For the installer, follow [Quick install](#quick-install-on-raspberry-pi).

### Build and run

Use a C++17 compiler, Make, pkg-config, SDL3 development libraries and Python 3.9+ with system time zone data. Keep `weather.py` in the project root, one directory above the executable. On a Raspberry Pi with access to the display and input devices, run the following from the console.

```sh
make
SDL_VIDEO_DRIVER=kmsdrm ./build/phosphor
```

For a desktop preview with a five-second idle timer, run `./build/phosphor --window --simulate --idle 5`.

At the clock, press **1–6** to preview dawn through night, **W** to cycle through [weather effects](../PROJECT.md#weather-on-the-lake), **0** for live time and weather, **G** for display calibration and **Ctrl+C** to exit. Escape stays on the clock. The default motion input is BCM 17, active high. The clock stays bright if GPIO is unavailable.

### Standalone Pi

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
