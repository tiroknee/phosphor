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
