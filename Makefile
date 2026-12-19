# GNU make on Linux and macOS, mingw32-make on Windows.
#   make        build the game
#   make test   build and run the tests
CXXFLAGS ?= -O2
override CXXFLAGS += -std=c++11 -Wall -Wextra -pedantic -Isrc

ifeq ($(OS),Windows_NT)
  SHELL   := cmd.exe
  EXE     := .exe
  LDFLAGS += -static
  MKDIR    = if not exist build mkdir build
  CLEAN    = if exist build rmdir /S /Q build
  RUNTESTS = build\tests.exe
else
  EXE     :=
  LDFLAGS += -pthread
  MKDIR    = mkdir -p build
  CLEAN    = rm -rf build
  RUNTESTS = ./build/tests
endif

HEADERS := $(wildcard src/*.h)
CORE    := $(patsubst src/%.cpp,build/%.o,$(filter-out src/main.cpp,$(wildcard src/*.cpp)))

.PHONY: all test clean

all: build/tictactoe$(EXE)

test: build/tests$(EXE)
	$(RUNTESTS)

build/tictactoe$(EXE): $(CORE) build/main.o
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

build/tests$(EXE): $(CORE) build/tests.o
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

build/%.o: src/%.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/tests.o: tests/tests.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	$(MKDIR)

clean:
	$(CLEAN)
