cmake_minimum_required(VERSION 3.25)

project(OmegaEngine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Two levels below the root, so "../../Assets" also works when running from here.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin/$<CONFIG>")

option(OMEGA_BUILD_EXAMPLES "Build the examples" ON)
option(OMEGA_THREAD_SANITIZER "Stop the tests when two threads use the same memory without waiting for each other" OFF)

include(CTest)
include(cmake/OmegaOptions.cmake)
include(cmake/OmegaShaders.cmake)

find_package(RapidJSON CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(stb CONFIG REQUIRED)
find_package(miniaudio CONFIG REQUIRED)

add_subdirectory(Framework)
add_subdirectory(Engine)
add_subdirectory(Tools)

if(OMEGA_BUILD_EXAMPLES)
	add_subdirectory(Examples)
endif()

if(BUILD_TESTING)
	find_package(GTest CONFIG REQUIRED)
	add_subdirectory(UnitTests)
endif()
