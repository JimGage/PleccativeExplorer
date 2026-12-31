cmake_minimum_required(VERSION 3.16)

project(PleccativeExplorer LANGUAGES CXX)

if(NOT UNIX)
    message(FATAL_ERROR "This CMake configuration builds the X11 backend and is supported only on Unix-like systems.")
endif()

find_package(X11 REQUIRED)
find_package(Threads REQUIRED)

add_executable(PleccativeExplorer
    source/application/PleccativeExplorerX11.cpp
    source/application/DrawBuffer.cpp
    source/application/DrawBufferX11.cpp
    source/application/FractalGenerator.cpp
    source/math/TDynamicNumber.cpp
    source/math/TFixedPoint.cpp
    source/math/Vector2i.cpp
)

target_include_directories(PleccativeExplorer PRIVATE
    source
)

target_compile_features(PleccativeExplorer PRIVATE cxx_std_20)

target_link_libraries(PleccativeExplorer PRIVATE
    X11::X11
    Threads::Threads
)

set_target_properties(PleccativeExplorer PROPERTIES
    CXX_EXTENSIONS OFF
)
