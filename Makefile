CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
build/phosphor: main.cpp lake.hpp motion.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) main.cpp -o $@ $$(pkg-config --cflags --libs sdl3)

.PHONY: test
test: build/test
	./build/test

build/test: test.cpp lake.hpp motion.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) test.cpp -o $@
