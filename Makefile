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

build/phosphor: main.cpp health.hpp display_power.hpp photo_worker.hpp lake.hpp rescue.hpp rescue_coast.hpp scenery.hpp motion.hpp lakeside.hpp agenda.hpp effects.hpp living.hpp weather.hpp weather_worker.hpp agenda_worker.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) main.cpp -o $@ $(SDL_FLAGS) $(DRM_FLAGS) $(SYSTEMD_FLAGS)

.PHONY: test
test: build/test
	./build/test
	python3 -B test_weather.py
	python3 -B test_health.py
	python3 -B test_install.py
	@if test -x build/photo-env/bin/python; then build/photo-env/bin/python -B test_photos.py; else echo "Skipping optional photo tests (run make photos)"; fi
	@if test -x build/calendar-env/bin/python; then build/calendar-env/bin/python -B test_agenda.py; else echo "Skipping optional calendar tests (run make calendar)"; fi

build/test: test.cpp test_rescue.hpp test_ui.hpp test_controls.hpp test_scenery.hpp lake.hpp rescue.hpp rescue_coast.hpp scenery.hpp motion.hpp lakeside.hpp agenda.hpp effects.hpp living.hpp weather.hpp test_weather.hpp test_effects.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) test.cpp -o $@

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

.PHONY: lab-setup test-pi3
lab-setup:
	python3 -B lab/pi3.py setup

test-pi3:
	python3 -B lab/pi3.py test

# Standalone browser clock. Emscripten 4.0.15, no SDL or server required.
.PHONY: web
web:
	mkdir -p build
	em++ -std=c++17 -O3 -sSTACK_SIZE=1048576 -sINITIAL_MEMORY=33554432 web/clock.cpp --no-entry -sSINGLE_FILE -sMODULARIZE \
		-sEXPORT_NAME=Phosphor -sENVIRONMENT=web -sEXPORTED_RUNTIME_METHODS=HEAPU8,FS,UTF8ToString \
		-o build/clock.js
	python3 -c 'from pathlib import Path; Path("docs/index.html").write_text(Path("web/shell.html").read_text().replace("<!-- LICENSE -->", "<!--\n" + Path("LICENSE").read_text() + "-->").replace("/* CLOCK */", Path("build/clock.js").read_text()))'
