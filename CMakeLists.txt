cmake_minimum_required(VERSION 3.16)
project(DoAnCaro VERSION 3.0.0 LANGUAGES CXX)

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
    members/02-game-rules/ai_player.cpp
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
    members/02-game-rules/ai_player.cpp
    members/04-gameplay-ui-stats/statistics.cpp
    members/01-core-save-load/test_save_load.cpp
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/members/02-game-rules/test_game_rules.cpp")
    list(APPEND CARO_TEST_SOURCES members/02-game-rules/test_game_rules.cpp)
endif()

add_executable(tests ${CARO_TEST_SOURCES})
target_include_directories(tests PRIVATE ${CARO_INCLUDE_DIRS})

add_executable(layout_tests
    qa/test_layout.cpp common/console.cpp
    members/01-core-save-load/game_state.cpp
    members/03-effects-rendering/console_render.cpp)
target_include_directories(layout_tests PRIVATE ${CARO_INCLUDE_DIRS})

add_executable(clock_tests qa/test_match_clock.cpp
    members/01-core-save-load/game_state.cpp
    members/01-core-save-load/save_load.cpp
    members/02-game-rules/win_checker.cpp
    members/02-game-rules/game_rules.cpp
    members/02-game-rules/ai_player.cpp
    members/04-gameplay-ui-stats/statistics.cpp)
target_include_directories(clock_tests PRIVATE ${CARO_INCLUDE_DIRS})

add_executable(ai_tests qa/test_ai.cpp
    members/01-core-save-load/game_state.cpp
    members/01-core-save-load/save_load.cpp
    members/02-game-rules/win_checker.cpp
    members/02-game-rules/game_rules.cpp
    members/02-game-rules/ai_player.cpp)
target_include_directories(ai_tests PRIVATE ${CARO_INCLUDE_DIRS})

add_executable(history_tests qa/test_history.cpp
    members/01-core-save-load/game_state.cpp
    members/01-core-save-load/save_load.cpp
    members/02-game-rules/win_checker.cpp
    members/02-game-rules/game_rules.cpp
    members/04-gameplay-ui-stats/statistics.cpp)
target_include_directories(history_tests PRIVATE ${CARO_INCLUDE_DIRS})

# Standard entry point for regression testing from a fresh build.
enable_testing()
foreach(suite tests layout_tests clock_tests ai_tests history_tests)
    add_test(NAME ${suite} COMMAND ${suite})
endforeach()

# Caro 3.0: optional native GUI. No third-party downloads:
# Windows = Win32/GDI, Linux = X11, macOS = Cocoa.
option(CARO_BUILD_PIXEL "Build the standalone Pixel Edition" ON)
set(CARO_PIXEL_CORE
    members/01-core-save-load/game_state.cpp
    members/01-core-save-load/save_load.cpp
    members/02-game-rules/win_checker.cpp
    members/02-game-rules/game_rules.cpp
    members/02-game-rules/ai_player.cpp
    members/04-gameplay-ui-stats/statistics.cpp
    members/04-gameplay-ui-stats/pixel_session.cpp)
if(CARO_BUILD_PIXEL)
    if(WIN32)
        set(PIXEL_SUPPORTED TRUE)
        set(PIXEL_LIBS user32 gdi32)
    elseif(APPLE)
        # macOS: native Cocoa backend (no XQuartz needed). Needs Xcode Command Line Tools.
        enable_language(OBJCXX)
        set(PIXEL_SUPPORTED TRUE)
        set(PIXEL_BACKEND common/pixel_window_mac.mm)
        set_source_files_properties(common/pixel_window_mac.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
        set(PIXEL_LIBS "-framework Cocoa" "-framework QuartzCore")
    elseif(UNIX)
        find_package(X11 QUIET)
        if(X11_FOUND)
            set(PIXEL_SUPPORTED TRUE)
            set(PIXEL_LIBS ${X11_LIBRARIES})
            # Optional Xft (libxft-dev): Vietnamese text with diacritics. Without it, plain X11 fonts are used.
            find_package(PkgConfig QUIET)
            if(PkgConfig_FOUND)
                pkg_check_modules(XFT QUIET IMPORTED_TARGET xft)
            endif()
            if(XFT_FOUND)
                list(APPEND PIXEL_LIBS PkgConfig::XFT)
                set(PIXEL_DEFS CARO_PIXEL_XFT)
                message(STATUS "Caro Pixel: Xft found, UTF-8 text enabled")
            else()
                message(STATUS "Caro Pixel: Xft not found, text falls back to ASCII (install libxft-dev for diacritics)")
            endif()
        endif()
    endif()
    if(PIXEL_SUPPORTED)
        add_executable(caro_pixel WIN32 ${CARO_PIXEL_CORE}
            common/pixel_window.cpp ${PIXEL_BACKEND}
            members/03-effects-rendering/pixel_painter.cpp
            members/05-menu-integration/pixel_main.cpp)
        target_include_directories(caro_pixel PRIVATE ${CARO_INCLUDE_DIRS} ${X11_INCLUDE_DIR})
        target_link_libraries(caro_pixel PRIVATE ${PIXEL_LIBS})
        target_compile_definitions(caro_pixel PRIVATE ${PIXEL_DEFS})
    else()
        message(WARNING "Native graphics backend unavailable. Console caro remains available.")
    endif()
endif()
add_executable(pixel_tests qa/test_pixel.cpp ${CARO_PIXEL_CORE})
target_include_directories(pixel_tests PRIVATE ${CARO_INCLUDE_DIRS})
add_test(NAME pixel_tests COMMAND pixel_tests)
