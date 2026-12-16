# Developing PHOSPHOR

Clone the repository and run commands from its root.

```sh
git clone https://github.com/tiroknee/phosphor.git
cd phosphor
make test
```

For a native desktop window, install SDL3 development libraries and pkg-config, then run `make` and `./build/phosphor --window --no-gpio`. See [manual Pi setup](docs/raspberry-pi.md#manual-setup) for the display and service requirements.

## Source layout

The native and browser builds share one [application controller](src/core/controller.hpp). Each host passes in elapsed time, key events and the wall clock. The controller advances the simulation and returns a 640×360 frame, cursor, brightness and time until the next update. A host can reuse the previous frame while only the cursor changes.

| Directory | Responsibilities |
| --- | --- |
| [src/core](src/core/) | Controller, menus, landscapes, effects, data models and Sound Rescue |
| [src/native](src/native/) | SDL window and input, Pi hardware, watchdog and background workers |
| [web](web/) | WebAssembly bindings, browser controls and storage, sample data and browser tests |
| [tests](tests/) | C++ and Python suites, including controller checks shared with WebAssembly |
| [lab](lab/) | Offline Pi 3B and Zero 2 W experiments |
| [docs](docs/) | Published clock, screenshots and concept art |

Keep behavior shared by both hosts in the controller or the relevant core module. Keep device operations and browser APIs in the host adapters. Python helpers, installer and service units remain at the root so existing launch commands and release paths stay valid. Build outputs in `build/` and the generated Pages files `docs/index.html` and `docs/PHOSPHOR.zip` are ignored by Git.

## Tests

Run `make test-pi3` for a Pi 3B guest or `make test-zero2w` for a 512 MiB Zero 2 W approximation. The [offline Pi lab guide](lab/README.md) covers setup, measurements and limitations.

From the source checkout, run `make test` with a C++17 compiler, Make and Python 3.9+. Run `make calendar` and `make photos` first to include both optional suites. Tests cover rendering, navigation, preferences, simulated wake, weather, health reporting and installer behavior. Installer tests simulate the Pi’s package manager and services.

On macOS, `make previews` runs the renderer tests and exports the five sample screens to `docs/previews/` using `sips`. It uses fixture data and requires no live accounts.

See [the project plan](PROJECT.md) for options, hardware checks and the [follow-up backlog](PROJECT.md#follow-up-backlog).

### Rebuild the browser clock

With Emscripten 4.0.15 activated, run `make test-web-controller` to run shared assertions natively and under Node and compare six fixed frames byte for byte (three landscapes at dusk, menu, mode selection and Free Play). Then run `make web` and open `docs/index.html`. The file embeds the WebAssembly renderer and needs no server. Edit `web/clock.cpp` and `web/shell.html`, then regenerate the HTML after changes to the preview or shared renderer.

With Playwright and its Chromium and WebKit browsers installed, run `node web/test.cjs` to exercise the offline file, or pass a URL to test a hosted build.

### Automatic publishing

[GitHub Actions](https://github.com/tiroknee/phosphor/actions/workflows/pages.yml) runs the native and Python tests, checks native and WebAssembly parity, builds the clock and exercises it in Chromium and WebKit on pull requests and pushes to `main`. The optional Python photo and calendar environments are only tested when installed.

After all checks pass on `main`, the workflow publishes `docs/` to GitHub Pages with the freshly built clock and a ZIP of that same HTML file. A failed check leaves the previous site live. Commit source changes only. To rebuild without a new commit, choose **Run workflow** on `main`.
