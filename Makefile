CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -I. -Icommon \
            -Imembers/01-core-save-load \
            -Imembers/02-game-rules \
            -Imembers/03-effects-rendering \
            -Imembers/04-gameplay-ui-stats \
            -Imembers/05-menu-integration

# Console build only needs console.cpp; the Pixel window backend is built by `make pixel`.
COMMON_SRCS := common/console.cpp

# ---- Platform detection (Linux / macOS / Windows MSYS2-MinGW) ----
ifeq ($(OS),Windows_NT)
  PLATFORM := windows
else
  PLATFORM := $(shell uname -s)
endif
ifeq ($(PLATFORM),Darwin)
  CXX         := clang++
  PIXEL_EXTRA := common/pixel_window_mac.mm
  PIXEL_LIBS  := -framework Cocoa -framework QuartzCore
  PIXEL_FLAGS := -fobjc-arc
else ifeq ($(PLATFORM),windows)
  PIXEL_EXTRA :=
  PIXEL_LIBS  := -luser32 -lgdi32 -mwindows
  PIXEL_FLAGS :=
else
  PIXEL_EXTRA :=
  PIXEL_LIBS  := -lX11
  PIXEL_FLAGS :=
  # Optional Xft (libxft-dev) gives Vietnamese diacritics; detected automatically.
  ifeq ($(shell pkg-config --exists xft 2>/dev/null && echo yes),yes)
    PIXEL_FLAGS += -DCARO_PIXEL_XFT $(shell pkg-config --cflags xft)
    PIXEL_LIBS  += $(shell pkg-config --libs xft)
  endif
endif

PIXEL_CORE := \
    members/01-core-save-load/game_state.cpp \
    members/01-core-save-load/save_load.cpp \
    members/02-game-rules/win_checker.cpp \
    members/02-game-rules/game_rules.cpp \
    members/02-game-rules/ai_player.cpp \
    members/04-gameplay-ui-stats/statistics.cpp \
    members/04-gameplay-ui-stats/pixel_session.cpp

PIXEL_SRCS := $(PIXEL_CORE) common/pixel_window.cpp $(PIXEL_EXTRA) \
    members/03-effects-rendering/pixel_painter.cpp \
    members/05-menu-integration/pixel_main.cpp

CORE_SRCS := \
    members/01-core-save-load/game_state.cpp \
    members/01-core-save-load/save_load.cpp \
    members/02-game-rules/win_checker.cpp \
    members/02-game-rules/game_rules.cpp \
    members/02-game-rules/ai_player.cpp

UI_SRCS := \
    $(COMMON_SRCS) \
    members/03-effects-rendering/console_render.cpp \
    members/03-effects-rendering/effect.cpp \
    members/04-gameplay-ui-stats/game_screen.cpp \
    members/04-gameplay-ui-stats/statistics.cpp \
    members/05-menu-integration/main_menu.cpp \
    members/05-menu-integration/application.cpp

TEST_SRCS := \
    $(CORE_SRCS) \
    members/04-gameplay-ui-stats/statistics.cpp \
    members/01-core-save-load/test_save_load.cpp \
    $(wildcard members/02-game-rules/test_game_rules.cpp)

.PHONY: all clean run test pixel run-pixel test-pixel

all: caro tests

caro: $(CORE_SRCS) $(UI_SRCS) members/05-menu-integration/main.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

tests: $(TEST_SRCS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: tests
	./tests

# Pixel Edition (graphical). Linux: needs libx11-dev. macOS: needs Xcode Command Line Tools.
pixel: caro_pixel

caro_pixel: $(PIXEL_SRCS)
	$(CXX) $(CXXFLAGS) $(PIXEL_FLAGS) $^ -o $@ $(PIXEL_LIBS)

run-pixel: caro_pixel
	./caro_pixel

pixel_tests: qa/test_pixel.cpp $(PIXEL_CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@

test-pixel: pixel_tests
	./pixel_tests

clean:
	rm -rf caro caro.exe tests tests.exe layout_tests layout_tests.exe clock_tests clock_tests.exe ai_tests ai_tests.exe history_tests history_tests.exe caro_pixel caro_pixel.exe pixel_tests pixel_tests.exe build build_pixel caro_3d caro_3d.exe threat_hint_tests threat_hint_tests.exe build_3d

.PHONY: test-layout
test-layout:
	$(CXX) $(CXXFLAGS) qa/test_layout.cpp common/console.cpp members/01-core-save-load/game_state.cpp members/03-effects-rendering/console_render.cpp -o layout_tests
	./layout_tests

.PHONY: test-clock
test-clock: clock_tests
	./clock_tests

clock_tests: qa/test_match_clock.cpp $(CORE_SRCS) members/04-gameplay-ui-stats/statistics.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: test-ai
test-ai: ai_tests
	./ai_tests

ai_tests: qa/test_ai.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: test-history
test-history: history_tests
	./history_tests

history_tests: qa/test_history.cpp $(CORE_SRCS) members/04-gameplay-ui-stats/statistics.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

# ---- Caro 3D Edition (raylib) ----
# Needs raylib >= 5.5 installed: macOS `brew install raylib`, MSYS2 `pacman -S mingw-w64-x86_64-raylib`,
# Linux: build raylib from source or use CMake (./build_3d.sh downloads it automatically).
D3_SRCS := $(PIXEL_CORE) members/06-3d-edition/threat_hints.cpp members/06-3d-edition/scene3d.cpp members/06-3d-edition/world3d.cpp members/06-3d-edition/procgen3d.cpp \
    members/06-3d-edition/audio3d.cpp members/06-3d-edition/avatar3d.cpp members/06-3d-edition/caro3d_main.cpp
RAYLIB_CFLAGS := $(shell pkg-config --cflags raylib 2>/dev/null)
RAYLIB_LIBS   := $(shell pkg-config --libs raylib 2>/dev/null)
ifeq ($(RAYLIB_LIBS),)
  RAYLIB_LIBS := -lraylib
endif
ifeq ($(PLATFORM),Darwin)
  RAYLIB_LIBS += -framework IOKit -framework Cocoa -framework OpenGL
else ifeq ($(PLATFORM),windows)
  RAYLIB_LIBS += -lopengl32 -lgdi32 -lwinmm
else
  RAYLIB_LIBS += -lGL -lm -lpthread -ldl
endif

.PHONY: 3d run-3d test-hints
3d: caro_3d

caro_3d: $(D3_SRCS)
	$(CXX) $(CXXFLAGS) -Wno-missing-field-initializers -Imembers/06-3d-edition $(RAYLIB_CFLAGS) $^ -o $@ $(RAYLIB_LIBS)

run-3d: caro_3d
	./caro_3d

threat_hint_tests: qa/test_threat_hints.cpp members/06-3d-edition/threat_hints.cpp members/01-core-save-load/game_state.cpp members/02-game-rules/win_checker.cpp members/02-game-rules/game_rules.cpp
	$(CXX) $(CXXFLAGS) -Imembers/06-3d-edition $^ -o $@

test-hints: threat_hint_tests
	./threat_hint_tests
