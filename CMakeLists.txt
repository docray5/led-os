cmake_minimum_required(VERSION 3.20)
project(main VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CRITICAL FOR CLANGD / NVIM:
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_WS2812 "Enable Raspberry Pi WS2812B-64 driver (rpi_ws281x)" OFF)

# Define executable
add_executable(main
    src/Main.cpp

    src/apps/DemoApp.h
    src/apps/PixelApp.h
    src/apps/SnakeApp.h
    src/apps/MenuApp.h
    src/apps/CarDodgeApp.h
    src/apps/AudioApp.h

    src/core/Canvas.cpp
    src/core/Canvas.h
    src/core/Engine.cpp
    src/core/Engine.h
    src/core/Types.h
    src/core/Graphics.h
    src/core/Transition.h
    src/core/BootAnimation.h

    src/drivers/DisplayDriver.h
    src/drivers/TerminalDriver.cpp
    src/drivers/TerminalDriver.h
    src/drivers/Ws2812Driver.cpp
    src/drivers/Ws2812Driver.h

    src/inputs/InputSystem.h
    src/inputs/TerminalInput.cpp
    src/inputs/TerminalInput.h

    src/audio/AudioAnalyzer.h
    src/audio/AudioCapture.h
    src/audio/AudioCapture.cpp
)

# Specify header search paths
target_include_directories(main PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Modern strict compiler warnings
if(MSVC)
    target_compile_options(main PRIVATE /W4)
else()
    target_compile_options(main PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Optional Raspberry Pi WS2812B hardware support
if(ENABLE_WS2812)
    find_path(WS2811_INCLUDE_DIR ws2811.h
        HINTS /usr/local/include/ws2811 /usr/local/include /usr/include/ws2811 /usr/include
    )
    find_library(WS2811_LIBRARY ws2811
        HINTS /usr/local/lib /usr/lib
    )

    if(NOT WS2811_INCLUDE_DIR OR NOT WS2811_LIBRARY)
        message(FATAL_ERROR
            "rpi_ws281x not found. Install it first or configure with -DENABLE_WS2812=OFF"
        )
    endif()

    target_compile_definitions(main PRIVATE ENABLE_WS2812)
    # SYSTEM prevents -Wpedantic warnings from C headers inside rpi_ws281x
    target_include_directories(main SYSTEM PRIVATE ${WS2811_INCLUDE_DIR})
    target_link_libraries(main PRIVATE ${WS2811_LIBRARY} m)
endif()

option(ENABLE_ALSA "Enable Linux ALSA USB microphone capture" OFF)
if(ENABLE_ALSA)
    target_compile_definitions(main PRIVATE ENABLE_ALSA)
    target_link_libraries(main PRIVATE asound)
endif()
