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
    src/Canvas.cpp
    src/Canvas.h
    src/DemoApp.h
    src/DisplayDriver.h
    src/Engine.cpp
    src/Engine.h
    src/InputSystem.h
    src/Main.cpp
    src/PixelApp.h
    src/TerminalDriver.cpp
    src/TerminalDriver.h
    src/TerminalInput.cpp
    src/TerminalInput.h
    src/Types.h
    src/Ws2812Driver.cpp
    src/Ws2812Driver.h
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
