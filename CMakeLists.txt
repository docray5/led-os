cmake_minimum_required(VERSION 3.20)
project(main VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CRITICAL FOR CLANGD / NVIM:
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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
