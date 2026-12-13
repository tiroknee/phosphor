CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
ifeq ($(shell uname -s),Linux)
DRM_FLAGS = $(shell pkg-config --exists libdrm && echo -DPHOSPHOR_DRM && pkg-config --cflags --libs libdrm)
endif

build/phosphor: main.cpp display_power.hpp lake.hpp motion.hpp lakeside.hpp agenda.hpp effects.hpp weather.hpp weather_worker.hpp agenda_worker.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) main.cpp -o $@ $$(pkg-config --cflags --libs sdl3) $(DRM_FLAGS)

.PHONY: test
test: build/test
	./build/test
	python3 -B test_weather.py
	@if test -x build/calendar-env/bin/python; then build/calendar-env/bin/python -B test_agenda.py; else echo "Skipping optional calendar tests (run make calendar)"; fi

build/test: test.cpp test_ui.hpp lake.hpp motion.hpp lakeside.hpp agenda.hpp effects.hpp weather.hpp test_weather.hpp test_effects.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) test.cpp -o $@

.PHONY: calendar
calendar:
	python3 -m venv build/calendar-env
	build/calendar-env/bin/python -m pip install -r requirements-calendar.in
