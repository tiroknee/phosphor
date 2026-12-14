# PHOSPHOR changelog

## 1.0.0-rc.2 · Sound Rescue

- Type **RESCUE** and press **Enter** at the clock or in the Space menu to play [Sound Rescue](docs/sound-rescue.md). Fly across Puget Sound, hoist survivors and bring them to safety through changing weather and night shifts.
- Shake and clear incorrect clock commands without revealing the shortcut.
- Add an offline Raspberry Pi 3B test lab for ARM64 builds and headless checks.

### Included from RC1

- Protect calendar changes from stale writes and interpret floating event times in the display zone.
- Require two watchdog advances during installation. Send the first display heartbeat after the first frame.
- Include end-of-day sampling gaps in finalized UTC health reports.
- Build a private copy of PHOSPHOR with `python3 install.py`. The installer checks the heartbeat and health sampler and supports recovery after interruption.
- Migrate from 0.x and restore the old service if setup fails. After a successful upgrade, rollback supports one previous published release starting with 1.0.0.
- Remove an installer-managed copy without deleting the album, calendar, settings or health history.
- Add [sample screens](docs/clock.md#sample-screens), keyboard controls, privacy notes and troubleshooting steps.

The installer has passed local simulations. [Release checks](PROJECT.md#release-checklist) on the Pi remain open.

## 0.9 · Unattended operation

Added a display-loop watchdog, five-minute health sampling, daily summaries and 14 days of local diagnostics. [PR #9](https://github.com/tiroknee/phosphor/pull/9)

## 0.8 · Everyday controls

Added keyboard help, settings pages, hidden calendar titles, pixel shift and a confirmation step for restoring defaults. [PR #8](https://github.com/tiroknee/phosphor/pull/8)

## 0.7 · Living landscapes

Added birds, jumping fish, a Seattle ferry and other scene animation. Press **A** to preview the action. [PR #7](https://github.com/tiroknee/phosphor/pull/7)

## 0.6 · Scenes

Added Lake, Canyon and Seattle, scene rotation, local photo albums and night brightness controls. [PR #6](https://github.com/tiroknee/phosphor/pull/6)

## 0.5 · Standalone operation

Added startup without login, automatic restart and HDMI standby. Escape stays on the clock and Ctrl+C exits. [PR #5](https://github.com/tiroknee/phosphor/pull/5)

## 0.4 · Today

Added a read-only Google Calendar agenda with day navigation and an optional next appointment on the clock. [PR #4](https://github.com/tiroknee/phosphor/pull/4)

## 0.3 · Weather

Added local conditions, a forecast, weather effects and location-based daylight timing. [PR #3](https://github.com/tiroknee/phosphor/pull/3)

## 0.2 · Lakeside

Added a keyboard menu and saved preferences. [PR #2](https://github.com/tiroknee/phosphor/pull/2)

## 0.1 · Night Lake

Introduced the landscape clock, daylight cycle and motion input. [PR #1](https://github.com/tiroknee/phosphor/pull/1)
