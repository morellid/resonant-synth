cmake_minimum_required(VERSION 3.22)
project(ResonantSynth VERSION 0.1.0 LANGUAGES C CXX)

# The core and the render CLI do not depend on JUCE (and build for WebAssembly).
# The plugin is opt-in with RESONANT_PLUGIN=ON and downloads JUCE at configure.
option(RESONANT_PLUGIN "Build the VST3/AU/Standalone plugin with JUCE" OFF)
option(RESONANT_TEST "Build the C++ tests" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()
if(MSVC)
  add_compile_options(/utf-8)
endif()

include(FetchContent)
add_subdirectory(core)

if(NOT EMSCRIPTEN)
  FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa)
  FetchContent_MakeAvailable(nlohmann_json)
  add_subdirectory(render)
endif()

if(EMSCRIPTEN)
  add_subdirectory(web)
endif()

if(RESONANT_TEST AND NOT EMSCRIPTEN)
  enable_testing()
  FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.12
    GIT_SHALLOW TRUE)
  set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(doctest)
  add_subdirectory(test)
endif()

if(RESONANT_PLUGIN)
  # JUCE 8: AGPLv3 or commercial. Only plugin/ links it; the core stays MIT.
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
  add_subdirectory(plugin)
endif()
