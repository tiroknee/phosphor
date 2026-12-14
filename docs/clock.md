# Using PHOSPHOR

[Try it now](https://tiroknee.github.io/phosphor/) · [Keyboard](#keyboard) · [Scenes](#scenes-and-night-mode) · [Sound Rescue](sound-rescue.md) · [Pi setup](raspberry-pi.md)

The clock draws a 640×360 landscape and scales it to the display. The sun travels behind the digits and reflects on the lake. The star field stays fixed at night. Sunrise and sunset are calculated offline after the first location lookup.

## Meeting reminders

The live clock wakes and shows a silent countdown **5 minutes** before a timed calendar event by default. In **Settings → 3 System → Reminder**, choose **Off**, **1**, **5**, **10**, **15** or **30** minutes. Press **Esc** to dismiss it or let it close when the event starts. The reminder says **MEETING** by default. To see the title, enable **Next on Clock** and leave **Hide Titles** off in System settings.

Reminders pause during time and weather previews, while using other screens, after a failed calendar sync or when the last sync is 20 minutes old.

## Keyboard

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
| Native app | **Ctrl+C** | Exit to the console |

In **Settings**, press **Tab** to cycle pages or jump directly with **1–3**. Up and Down select a row. Left, Right or Enter adjust the value. Settings save on edit.

| Key | Page | Common adjustments |
| --- | --- | --- |
| 1 | Display | Units, clock format, brightness, phosphor color and optional pixel shift |
| 2 | Scenes | Landscape, rotation, animation, moon and night brightness |
| 3 | System | Motion, idle timers, calendar privacy, reset and location |

**Pixel Shift** moves the clock and its readouts one logical pixel every five minutes. The landscape stays put. This option is off by default.

To reset preferences, choose **System → Restore Defaults**, press **Enter** to review, then **Y** to confirm. **N** or **Escape** cancels. Your location, calendar connection, photos and Hide Titles choice are preserved. See [settings and persistence](../PROJECT.md#settings-and-persistence) for defaults and storage.

## Living landscapes

At the clock, press **P** to choose a landscape for preview, then **A** for a 21-second animation preview. Birds cross all three skies. On Lake, a fish jumps about two seconds after you press **A**. Try **6** for night and **W** for weather. **0** returns to live mode.

In normal use, flocks and fish appear at irregular intervals. Seattle has a ferry crossing, a turning Great Wheel and changing window lights. Lake has moving reflections and mist. Canyon has gliding condors and traveling shadows. Watch for occasional shooting stars on clear nights.

**Settings → Animation** on page 2 turns landscape and weather motion on or off. Motion pauses while the display is dimmed or asleep. Photos stay still. Animation and the **Motion** sensor setting are independent.

## Scenes and night mode

At the clock, press **P** to cycle through Canyon, Seattle and Lake. Lake is inspired by Crater Lake and Wizard Island in Oregon. Press **M** to toggle a preview of the current moon phase. Try **6** for night. **0** or **Space** clears previews without saving them.

For persistent changes, open **Settings** and press **2**. Select **Scene** to choose one landscape, Rotate Art or Photos. **Rotate Every** defaults to five minutes. **Moon Phase** is off by default.

**Night Limit** caps clock brightness between **Night Start** and **Night End** in local time. Choose 30% for a dimmer clock from 10 PM to 7 AM with the default hours. Leave the limit off to use normal brightness throughout the day.

## Browser and offline use

Use a keyboard to control the [browser clock](https://tiroknee.github.io/phosphor/). To use it offline, [download the ZIP](https://tiroknee.github.io/phosphor/PHOSPHOR.zip), unzip it and open `PHOSPHOR.html`. No installation is needed.

The browser runs the Pi’s clock, menus and game with sample weather and calendar events. Settings and high scores stay in your browser when storage is available. To try a local image for this session, open **Settings**, press **2** and use the left or right arrow to select **Photos**. Press **Enter** to choose a file, then **Esc** twice to see the clock. Live services, location lookup and motion sensing require the Pi setup.

On a Pi, you can also set up a [photo album](raspberry-pi.md#local-photos), [Google Calendar](raspberry-pi.md#google-calendar) and [weather](raspberry-pi.md#location).

## Sample screens

| Lake at dawn | Canyon at noon |
| :---: | :---: |
| ![Sunrise over Wizard Island and Crater Lake](previews/lake.png) | ![River winding through sunlit canyon walls](previews/canyon.png) |
| **Weather** | **Today** |
| ![Sample forecast with temperature, wind and daylight times](previews/weather.png) | ![Sample day with coffee and an Apple II club meeting](previews/today.png) |

These 640×360 previews come from the display renderer with sample data. The clock and landscapes work offline. Weather, Google Calendar, local photos and motion wake are optional.
