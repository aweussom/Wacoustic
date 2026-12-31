# SPDX-License-Identifier: GPL-3.0-or-later
# Wacoustic - VST3 for Windows 11. Build: pwsh -File ..\..\common\build.ps1 guitar\Wacoustic
cmake_minimum_required(VERSION 3.25)
project(Wacoustic VERSION 0.1.0 LANGUAGES C CXX RC)
include(../../common/cmake/TommyInstrument.cmake)

# the guitar itself: nothing but the standard library
add_library(guitar STATIC engine/guitar.cpp)
target_include_directories(guitar PUBLIC engine)
tommy_engine_options(guitar)
# ... and behind the shell's SoundEngine
add_library(guitar_engine STATIC product/GuitarEngine.cpp)
target_link_libraries(guitar_engine PUBLIC guitar)
tommy_engine_options(guitar_engine)

tommy_instrument(Wacoustic CODE WAcG ENGINE guitar_engine SOURCES product/Product.cpp)

# plays the engine into a file, for model/check_engine.py: cmake --build build --target render
add_executable(render engine/render.cpp)
target_link_libraries(render PRIVATE guitar)
