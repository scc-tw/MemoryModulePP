cmake_minimum_required(VERSION 3.20)
project(MemoryModulePP VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MMPP_BUILD_TESTS "Build unit tests" ON)
option(MMPP_BUILD_SHARED "Build as shared library" OFF)

include(cmake/mmpp_common.cmake)

add_subdirectory(3rdparty)
add_subdirectory(src)

if(MMPP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
