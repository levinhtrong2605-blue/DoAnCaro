CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -I. -Icommon \
            -Imembers/01-core-save-load \
            -Imembers/02-game-rules \
            -Imembers/03-effects-rendering \
            -Imembers/04-gameplay-ui-stats \
            -Imembers/05-menu-integration

COMMON_SRCS := $(wildcard common/*.cpp)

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

.PHONY: all clean run test

all: caro tests

caro: $(CORE_SRCS) $(UI_SRCS) members/05-menu-integration/main.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

tests: $(TEST_SRCS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: tests
	./tests

clean:
	rm -rf caro caro.exe tests tests.exe layout_tests layout_tests.exe clock_tests clock_tests.exe ai_tests ai_tests.exe history_tests history_tests.exe build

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
