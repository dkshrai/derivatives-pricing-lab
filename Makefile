CXX ?= c++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude

.PHONY: all test clean
all: build/derivatives-lab build/pricing-tests

build:
	mkdir -p build

build/derivatives-lab: src/main.cpp src/pricing.cpp include/pricing.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/main.cpp src/pricing.cpp -o $@

build/pricing-tests: tests/test_pricing.cpp src/pricing.cpp include/pricing.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/test_pricing.cpp src/pricing.cpp -o $@

test: all
	./build/pricing-tests
	./build/derivatives-lab --pairs 1000 --seed 42 --out build/scenario-test.csv
	test "$$(wc -l < build/scenario-test.csv)" -eq 9
	! ./build/derivatives-lab --pairs 1
	@if test -c /dev/full; then ! ./build/derivatives-lab --pairs 2 --out /dev/full; fi

clean:
	rm -rf build
