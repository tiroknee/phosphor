CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
build/phosphor: main.cpp lake.hpp motion.hpp lakeside.hpp effects.hpp weather.hpp weather_worker.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) main.cpp -o $@ $$(pkg-config --cflags --libs sdl3)

.PHONY: test
test: build/test
	./build/test
	python3 -B test_weather.py

build/test: test.cpp test_ui.hpp lake.hpp motion.hpp lakeside.hpp effects.hpp weather.hpp test_weather.hpp test_effects.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) test.cpp -o $@
