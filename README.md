# PHOSPHOR

A keyboard-driven picture frame for the Raspberry Pi. Night Lake is an offline pixel clock with a landscape that changes throughout the day.

## Weather and daylight 0.3

The clock draws a 640×360 landscape and scales it to the display. The sun travels behind the digits and reflects on the lake. The star field stays fixed at night. Sunrise and sunset are calculated offline after the first location lookup.

Press **Space** to open Lakeside. Use arrows and Enter or type **WEATHER**, **TODAY**, **SETTINGS** or **ABOUT**. Escape goes back one level. Today still uses sample appointments. Night Lake shows the latest temperature and weather symbol in the lower-right corner. Weather shows current conditions, a three-day outlook and local sunrise and sunset.

Settings save on edit. Use Up and Down to choose a preference and Left and Right to adjust it. See [settings and persistence](PROJECT.md#settings-and-persistence) for defaults and storage.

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

At the clock, press **1–6** to preview dawn through night, **W** to cycle through [weather effects](PROJECT.md#weather-on-the-lake), **0** for live time and weather, **G** for display calibration and **Escape** to exit. The default motion input is BCM 17, active high. The clock stays bright if GPIO is unavailable.

## Tests

Run `make test` with a C++17 compiler, Make and Python 3.9+. Weather tests use fixtures and simulated network failures. This checks scene selection, daylight motion, clock layering, repeatable rendering and simulated wake behavior without SDL or a Pi. It also tests menu navigation, preferences and idle return, and writes scene and page previews under `build/`.

See [the project plan](PROJECT.md) for options, hardware checks and the [follow-up backlog](PROJECT.md#follow-up-backlog).
