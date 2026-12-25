cmake_minimum_required(VERSION 3.21)
project(specan VERSION 0.1.0 LANGUAGES C CXX)

if (PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SPECAN_BUILD_GUI "Build the user interface, which needs Qt" ON)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(SpecanProgram)
include(SpecanTarget)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FFTW3F REQUIRED IMPORTED_TARGET fftw3f)

add_subdirectory(src/specan/core)
add_subdirectory(src/specan/display)
add_subdirectory(src/specan/recording)
add_subdirectory(src/specan/testing)

if (SPECAN_BUILD_GUI)
  add_subdirectory(src/specan/ui)
endif()

if (PROJECT_IS_TOP_LEVEL)
  enable_testing()
  add_subdirectory(tests)
endif()
