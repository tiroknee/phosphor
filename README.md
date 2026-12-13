# PHOSPHOR

A keyboard-driven picture frame for the Raspberry Pi. Night Lake is an offline pixel clock with a landscape that changes throughout the day.

## Night Lake 0.1

The clock draws a 640×360 landscape and scales it to the display. The sun travels behind the digits and reflects on the lake. The star field stays fixed at night. Sunrise and sunset use fixed local hours.

## Build and run

Use a C++17 compiler, Make, pkg-config and SDL3 development libraries. On a Raspberry Pi with access to the display and input devices, run the following from the console.

```sh
make
SDL_VIDEO_DRIVER=kmsdrm ./build/phosphor
```

For a desktop preview with a five-second idle timer, run `./build/phosphor --window --simulate --idle 5`.

Press **1–6** to preview dawn through night, **0** for local time, **G** for display calibration and **Escape** to exit. The default motion input is BCM 17, active high. The clock stays bright if GPIO is unavailable.

## Tests

Run `make test` with a C++17 compiler and Make. This checks scene selection, daylight motion, clock layering, repeatable rendering and simulated wake behavior without SDL or a Pi. It writes eight PPM frames under `build/`.

See [the project plan](PROJECT.md) for options, hardware checks and future work.
