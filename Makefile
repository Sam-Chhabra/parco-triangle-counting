# Build:  make            (bin/tc, bin/test_tc)
# Test:   make test
# Flags can be overridden, e.g.  make CXX=clang++ CXXFLAGS="-O3 -fopenmp -std=c++17"
CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -fopenmp -Wall -Wextra -DNDEBUG
COMMIT   := $(shell git rev-parse --short=12 HEAD 2>/dev/null || echo unknown)$(shell git diff --quiet HEAD -- src tests Makefile 2>/dev/null || echo -dirty)
DEFS     := -DTC_COMMIT=\"$(COMMIT)\" -DTC_FLAGS="\"$(CXXFLAGS)\""

SRC  := src/graph.cpp src/count.cpp src/model.cpp
HDR  := src/graph.hpp src/count.hpp src/model.hpp

all: bin/tc bin/test_tc bin/microbench

bin:
	mkdir -p bin

bin/tc: src/main.cpp $(SRC) $(HDR) Makefile | bin
	$(CXX) $(CXXFLAGS) $(DEFS) -o $@ src/main.cpp $(SRC)

bin/microbench: src/microbench.cpp Makefile | bin
	$(CXX) $(CXXFLAGS) -o $@ src/microbench.cpp

bin/test_tc: tests/test_tc.cpp $(SRC) $(HDR) Makefile | bin
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/test_tc.cpp $(SRC)

test: all
	./bin/test_tc
	./scripts/run_tests.sh

clean:
	rm -rf bin

.PHONY: all test clean
