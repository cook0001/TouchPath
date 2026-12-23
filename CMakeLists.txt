cmake_minimum_required(VERSION 3.22)
project(TouchPath VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the MSVC C/C++ runtime statically in Release so TouchPath.exe runs on any
# Windows 11 machine without requiring a separate VC++ Redistributable install.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_library(touchpath_core STATIC
    src/core/config.cpp
    src/core/gesture_engine.cpp
    src/core/button_state.cpp
    src/core/layout.cpp
)

target_include_directories(touchpath_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(touchpath_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(touchpath_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    add_executable(TouchPath WIN32
        src/win32/main.cpp
        src/win32/app.cpp
        src/win32/input_dispatcher.cpp
        src/win32/window_tracker.cpp
        src/win32/hud_renderer.cpp
        src/win32/hud_window.cpp
        src/win32/trackpad_window.cpp
        src/win32/tray_icon.cpp
        resources/touchpath.rc
    )

    target_link_libraries(TouchPath PRIVATE
        touchpath_core
        user32
        gdi32
        d2d1
        dwrite
        dwmapi
        ole32
        shell32
        shcore
        uuid
    )

    target_compile_definitions(TouchPath PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
    )

    if(MSVC)
        target_compile_options(TouchPath PRIVATE /W4 /permissive- /utf-8)
        # Prevent MSVC linker from auto-generating a duplicate manifest alongside touchpath.rc
        set_target_properties(TouchPath PROPERTIES LINK_FLAGS "/MANIFEST:NO")
    else()
        target_compile_options(TouchPath PRIVATE -Wall -Wextra -Wpedantic)
        target_link_options(TouchPath PRIVATE -municode)
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(touchpath_tests
        tests/test_core.cpp
    )
    target_link_libraries(touchpath_tests PRIVATE touchpath_core)
    if(MSVC)
        target_compile_options(touchpath_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(touchpath_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME touchpath_core_tests COMMAND touchpath_tests)
endif()
