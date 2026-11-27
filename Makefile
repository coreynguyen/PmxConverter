# pmxconv - MinGW-w64 build (native MSYS2 or cross from Linux)
#
#   make                         GUI + CLI (Windows)
#   make CROSS=x86_64-w64-mingw32-   cross compile from Linux
#   make cli-native              POSIX command line build (for tests)
#   make check                   run the round-trip tests (needs python3)

CROSS    ?=
CXX      := $(CROSS)g++
WINDRES  := $(CROSS)windres
BUILD    ?= build
CXXFLAGS ?= -O2
CXXFLAGS += -std=c++17 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-unused-variable \
            -Wno-unused-but-set-variable -Wno-missing-field-initializers -Wno-class-memaccess \
            -Wno-implicit-fallthrough -Wno-cast-function-type -Isrc/core -Isrc/core/formats
WINDEFS  := -DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00
LDSTATIC := -static -static-libgcc -static-libstdc++ -s

CORE := $(wildcard src/core/*.cpp)
APP  := src/app/convert.cpp
GUI  := $(wildcard src/gui/*.cpp)

WOBJ_CORE := $(patsubst src/%.cpp,$(BUILD)/win/%.o,$(CORE) $(APP))
WOBJ_GUI  := $(patsubst src/%.cpp,$(BUILD)/win/%.o,$(GUI))
WOBJ_CLI  := $(BUILD)/win/app/cli_main.o
NOBJ      := $(patsubst src/%.cpp,$(BUILD)/posix/%.o,$(CORE) $(APP) src/app/cli_main.cpp)

all: $(BUILD)/pmxconv.exe $(BUILD)/pmxconv-cli.exe $(BUILD)/lang.ini

$(BUILD)/lang.ini: data/lang.ini
	@mkdir -p $(BUILD)
	cp $< $@

$(BUILD)/win/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(WINDEFS) -c $< -o $@

$(BUILD)/win/pmxconv.res.o: res/pmxconv.rc res/pmxconv.manifest res/pmxconv.ico res/resource.h
	@mkdir -p $(dir $@)
	$(WINDRES) -I res $< -O coff -o $@

$(BUILD)/pmxconv.exe: $(WOBJ_CORE) $(WOBJ_GUI) $(BUILD)/win/pmxconv.res.o
	$(CXX) -municode -mwindows $^ -o $@ $(LDSTATIC) -lole32 -lshell32 -lcomdlg32 -ldwmapi -luxtheme -lgdi32 -luser32 -ladvapi32 -luuid

$(BUILD)/pmxconv-cli.exe: $(WOBJ_CORE) $(WOBJ_CLI) $(BUILD)/win/pmxconv.res.o
	$(CXX) $^ -o $@ $(LDSTATIC) -lshell32

$(BUILD)/posix/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

cli-native: $(BUILD)/pmxconv-cli $(BUILD)/lang.ini
$(BUILD)/pmxconv-cli: $(NOBJ)
	$(CXX) $^ -o $@

check: cli-native
	python3 tests/run_tests.py $(BUILD)/pmxconv-cli

clean:
	rm -rf $(BUILD)

.PHONY: all cli-native check clean
