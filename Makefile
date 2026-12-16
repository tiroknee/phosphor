ifeq ($(shell uname -s),Darwin)
ifneq ($(wildcard /opt/homebrew/include/SDL3/SDL.h),)
SDL_FLAGS ?= -I/opt/homebrew/include -L/opt/homebrew/lib -lSDL3
endif
endif
SDL_FLAGS ?= $(shell pkg-config --cflags --libs sdl3)
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
ifeq ($(shell uname -s),Linux)
SYSTEMD_FLAGS = $(shell pkg-config --exists libsystemd && echo -DPHOSPHOR_SYSTEMD && pkg-config --cflags --libs libsystemd)
DRM_FLAGS = $(shell pkg-config --exists libdrm && echo -DPHOSPHOR_DRM && pkg-config --cflags --libs libdrm)
endif

CORE_HEADERS := $(wildcard src/core/*.hpp)
NATIVE_HEADERS := $(wildcard src/native/*.hpp)
INCLUDES := -Isrc/core -Isrc/native
# Match WebAssembly's separate multiply and add when rounding color channels.
RENDER_FLAGS := -ffp-contract=off

build/phosphor: src/native/main.cpp Makefile $(CORE_HEADERS) $(NATIVE_HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(RENDER_FLAGS) $(INCLUDES) $< -o $@ $(SDL_FLAGS) $(DRM_FLAGS) $(SYSTEMD_FLAGS)

.PHONY: test
test: build/test
	./build/test
	PYTHONPATH=tests python3 -B -m unittest test_weather test_health test_install
	@if test -x build/photo-env/bin/python; then PYTHONPATH=tests build/photo-env/bin/python -B -m unittest test_photos; else echo "Skipping optional photo tests (run make photos)"; fi
	@if test -x build/calendar-env/bin/python; then PYTHONPATH=tests build/calendar-env/bin/python -B -m unittest test_agenda; else echo "Skipping optional calendar tests (run make calendar)"; fi

build/test: tests/test.cpp Makefile $(wildcard tests/*.hpp) $(CORE_HEADERS) $(NATIVE_HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(RENDER_FLAGS) $(INCLUDES) $< -o $@

.PHONY: calendar
calendar:
	python3 -m venv build/calendar-env
	build/calendar-env/bin/python -m pip install -r requirements-calendar.in

.PHONY: photos
photos:
	python3 -m venv build/photo-env
	build/photo-env/bin/python -m pip install "Pillow>=10"
	mkdir -p "$(HOME)/Pictures/PHOSPHOR"

# macOS documentation previews. Render fresh fixtures without reading live data.
.PHONY: previews
previews: build/test
	TZ=America/New_York ./build/test
	mkdir -p docs/previews
	sips -s format png build/art-2-18.ppm --out docs/previews/seattle.png
	sips -s format png build/art-0-6.ppm --out docs/previews/lake.png
	sips -s format png build/art-1-12.ppm --out docs/previews/canyon.png
	sips -s format png build/forecast.ppm --out docs/previews/weather.png
	sips -s format png build/page-3.ppm --out docs/previews/today.png

.PHONY: lab-setup test-pi3 test-zero2w
lab-setup:
	python3 -B lab/pi3.py setup

test-pi3:
	python3 -B lab/pi3.py test

test-zero2w:
	python3 -B lab/pi3.py test --profile zero2w

.PHONY: test-web-controller
test-web-controller:
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(RENDER_FLAGS) -Isrc/core -UNDEBUG tests/web_controller.cpp -o build/controller-native
	em++ -Isrc/core -std=c++17 -O3 $(RENDER_FLAGS) -UNDEBUG -sASSERTIONS=1 -sNODERAWFS -sSTACK_SIZE=1048576 \
		-sINITIAL_MEMORY=33554432 -sENVIRONMENT=node tests/web_controller.cpp -o build/test-controller.cjs
	TZ=UTC ./build/controller-native > build/controller-native.bin
	TZ=UTC node build/test-controller.cjs > build/controller-web.bin
	cmp build/controller-native.bin build/controller-web.bin

# Standalone browser clock. Emscripten 4.0.15, no SDL or server required.
.PHONY: web
web:
	mkdir -p build
	em++ -Isrc/core -std=c++17 -O3 $(RENDER_FLAGS) -sSTACK_SIZE=1048576 -sINITIAL_MEMORY=33554432 web/clock.cpp --no-entry -sSINGLE_FILE -sMODULARIZE \
		-sEXPORT_NAME=Phosphor -sENVIRONMENT=web -sEXPORTED_RUNTIME_METHODS=HEAPU8,FS,UTF8ToString \
		-o build/clock.js
	python3 -c 'from pathlib import Path; Path("docs/index.html").write_text(Path("web/shell.html").read_text().replace("<!-- LICENSE -->", "<!--\n" + Path("LICENSE").read_text() + "-->").replace("/* CLOCK */", Path("build/clock.js").read_text()))'
