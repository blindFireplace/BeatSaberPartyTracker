cmake_minimum_required(VERSION 3.22)

# Host tests are the default. Quest-specific toolchain setup must only run
# when BUILD_QUEST_MOD=ON; otherwise CI would try to configure Android.
option(BUILD_QUEST_MOD "Build the Beat Saber Quest mod (Android ARM64)" OFF)

if(BUILD_QUEST_MOD)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/utils.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/targets/quest.cmake)
endif()

project(beatsaber-party-tracker VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(BUILD_QUEST_MOD)
    set(SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
    file(GLOB_RECURSE CPP_SOURCES CONFIGURE_DEPENDS "${SOURCE_DIR}/*.cpp")

    # QPM configuration defines EXTERN_DIR and SHARED_DIR.
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/qpm.cmake)

    # QPM-generated extern.cmake uses COMPILE_ID as its target name.
    set(COMPILE_ID "${PROJECT_NAME}")

    add_library(${PROJECT_NAME} SHARED
        ${CPP_SOURCES}
        "${EXTERN_DIR}/includes/beatsaber-hook/shared/inline-hook/And64InlineHook.cpp"
    )

    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern.cmake")
        message(FATAL_ERROR
            "extern.cmake is missing. Run 'qpm restore' before configuring the Quest build.")
    endif()

    # Include after the target has been created.
    include("${CMAKE_CURRENT_SOURCE_DIR}/extern.cmake")

    target_include_directories(${PROJECT_NAME} PRIVATE
        "${INCLUDE_DIR}"
        "${SHARED_DIR}"
    )

    target_link_libraries(${PROJECT_NAME} PRIVATE log)

    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/strip.cmake)
else()
    # Portable core-only build. Do not compile the Quest entry point or use
    # Android/QPM dependencies in this configuration.
    enable_testing()

    add_library(tracker_core STATIC
        src/tracker.cpp
        src/jsonl_storage.cpp
    )
    target_include_directories(tracker_core PUBLIC "${INCLUDE_DIR}")

    add_executable(tracker_tests
        tests/tracker_tests.cpp
    )
    target_link_libraries(tracker_tests PRIVATE tracker_core)

    add_test(NAME tracker_core_tests COMMAND tracker_tests)
endif()
