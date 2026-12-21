cmake_minimum_required(VERSION 3.16)
project(BeatSaberPartyTrackerCore VERSION 0.2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(party_tracker_core STATIC
    src/tracker.cpp
    src/jsonl_storage.cpp
)
target_include_directories(party_tracker_core PUBLIC include)
target_compile_options(party_tracker_core PRIVATE -Wall -Wextra -Wpedantic)

include(CTest)
if(BUILD_TESTING)
    add_executable(tracker_tests tests/tracker_tests.cpp)
    target_link_libraries(tracker_tests PRIVATE party_tracker_core)
    add_test(NAME tracker_tests COMMAND tracker_tests)
endif()
