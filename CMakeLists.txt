cmake_minimum_required(VERSION 3.22)

# Configure the Quest toolchain before project() so CMake selects Android ARM64.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/utils.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/targets/quest.cmake)

project(beatsaber-party-tracker VERSION 0.3.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

file(GLOB_RECURSE CPP_SOURCES CONFIGURE_DEPENDS "${SOURCE_DIR}/*.cpp")

add_library(${PROJECT_NAME} SHARED ${CPP_SOURCES})

# QPM's generated extern.cmake applies dependency settings to this target
# through the COMPILE_ID variable. It must be set before extern.cmake is included.
set(COMPILE_ID ${PROJECT_NAME})

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/qpm.cmake)
include("${CMAKE_CURRENT_SOURCE_DIR}/extern.cmake")

target_include_directories(${PROJECT_NAME} PRIVATE
    "${INCLUDE_DIR}"
    "${SHARED_DIR}"
)

target_link_libraries(${PROJECT_NAME} PRIVATE log)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/strip.cmake)
