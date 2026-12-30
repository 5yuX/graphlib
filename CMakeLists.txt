cmake_minimum_required(VERSION 3.20)
project(graphlib
    LANGUAGES CXX
)

add_library(graphlib INTERFACE)

add_library(graphlib::graphlib ALIAS graphlib)

target_include_directories(graphlib INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(graphlib INTERFACE
    cxx_std_20
)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CMAKE_CXX_EXTENSIONS OFF)
    option(GRAPHLIB_BUILD_EXAMPLES "Build the graphlib example" ON)
    if(GRAPHLIB_BUILD_EXAMPLES)
        add_executable(graphlib_basic examples/basic.cpp)
        target_link_libraries(graphlib_basic PRIVATE graphlib::graphlib)
    endif()
endif()