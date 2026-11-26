cmake_minimum_required(VERSION 3.14)
project(DoAnCaro VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8 /EHsc)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    add_compile_options(-Wall -Wextra)
endif()

set(CARO_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/common
    ${CMAKE_CURRENT_SOURCE_DIR}/members/01-core-save-load
    ${CMAKE_CURRENT_SOURCE_DIR}/members/02-game-rules
    ${CMAKE_CURRENT_SOURCE_DIR}/members/03-effects-rendering
    ${CMAKE_CURRENT_SOURCE_DIR}/members/04-gameplay-ui-stats
    ${CMAKE_CURRENT_SOURCE_DIR}/members/05-menu-integration
)

set(CARO_LIB_SOURCES
    members/01-core-save-load/game_state.cpp
    members/01-core-save-load/save_load.cpp
    members/02-game-rules/win_checker.cpp
    members/02-game-rules/game_rules.cpp
    members/03-effects-rendering/console_render.cpp
    members/03-effects-rendering/effect.cpp
    members/04-gameplay-ui-stats/game_screen.cpp
    members/04-gameplay-ui-stats/statistics.cpp
    members/05-menu-integration/main_menu.cpp
    members/05-menu-integration/application.cpp
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/common/console.cpp")
    list(APPEND CARO_LIB_SOURCES common/console.cpp)
endif()

add_executable(caro
    ${CARO_LIB_SOURCES}
    members/05-menu-integration/main.cpp
)
target_include_directories(caro PRIVATE ${CARO_INCLUDE_DIRS})

set(CARO_TEST_SOURCES
    members/01-core-save-load/game_state.cpp
    members/01-core-save-load/save_load.cpp
    members/02-game-rules/win_checker.cpp
    members/02-game-rules/game_rules.cpp
    members/04-gameplay-ui-stats/statistics.cpp
    members/01-core-save-load/test_save_load.cpp
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/members/02-game-rules/test_game_rules.cpp")
    list(APPEND CARO_TEST_SOURCES members/02-game-rules/test_game_rules.cpp)
endif()

add_executable(tests ${CARO_TEST_SOURCES})
target_include_directories(tests PRIVATE ${CARO_INCLUDE_DIRS})
