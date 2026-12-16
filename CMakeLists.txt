cmake_minimum_required(VERSION 3.21)

project(dungeon_delve_core
        VERSION 0.1.0
        DESCRIPTION "Dungeon Delve encounter engine"
        LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language standard.
#
# The course targets C++20 as the floor. Your textbook is written to C++23;
# where the book uses something your compiler does not have yet, the course
# materials say so. Do not lower this.
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

# ---------------------------------------------------------------------------
# Warnings. These are on from Week 1 and they stay on.
# ---------------------------------------------------------------------------
if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Sanitizers.
#
# DD_SANITIZE is ON in the course-debug preset. The address sanitizer is what
# finds the memory problems in this codebase; it reports a leak, an
# out-of-bounds read, or a use-after-free at the moment it happens, with a
# stack trace, instead of as a mystery crash later.
#
# Not supported under MSVC in this configuration -- Windows students should
# use the course-debug-msvc preset and read the note in README.md.
# ---------------------------------------------------------------------------
option(DD_SANITIZE "Build with address and undefined-behavior sanitizers" OFF)

add_library(dd_sanitize_flags INTERFACE)

if(DD_SANITIZE AND NOT MSVC)
    target_compile_options(dd_sanitize_flags INTERFACE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -g)

    # Clang can always detect reads of a dead stack frame. GCC does it at
    # runtime instead, via ASAN_OPTIONS=detect_stack_use_after_return=1 --
    # see README.md. Only add the flag if this compiler understands it.
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag("-fsanitize-address-use-after-return=always"
                            DD_HAS_UAR_FLAG)
    if(DD_HAS_UAR_FLAG)
        target_compile_options(dd_sanitize_flags INTERFACE
            -fsanitize-address-use-after-return=always)
    endif()
    target_link_options(dd_sanitize_flags INTERFACE
        -fsanitize=address,undefined)
endif()

# ---------------------------------------------------------------------------
# The engine, built twice.
#
# dd_engine is the engine compiled with DD_NO_MAIN so the tests can link it.
# dungeon_delve is the playable program.
#
# Yes, compiling the same source file two different ways is an odd thing to
# find in a codebase. Make a note of it for TRIAGE.md.
# ---------------------------------------------------------------------------
add_library(dd_engine STATIC src/dungeon_delve.cpp)
target_include_directories(dd_engine PUBLIC include)
target_compile_definitions(dd_engine PRIVATE DD_NO_MAIN)
target_link_libraries(dd_engine PUBLIC dd_sanitize_flags)

add_executable(dungeon_delve src/dungeon_delve.cpp)
target_include_directories(dungeon_delve PRIVATE include)
target_link_libraries(dungeon_delve PRIVATE dd_sanitize_flags)

# ---------------------------------------------------------------------------
# Concept Lab programs.
#
# These are small standalone programs, one per week, that practice the week's
# idea outside the engine. They are not part of the game and nothing in the
# engine depends on them.
# ---------------------------------------------------------------------------
add_executable(ownership_audit labs/week01_ownership_audit/ownership_audit.cpp)
target_link_libraries(ownership_audit PRIVATE dd_sanitize_flags)

add_executable(prediction_table labs/week02_prediction_table/prediction_table.cpp)
target_link_libraries(prediction_table PRIVATE dd_sanitize_flags)

# ---------------------------------------------------------------------------
# Week 3 — Same Problem, Twice.
# ---------------------------------------------------------------------------
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_subdirectory(labs/week03_same_problem_twice)

# ---------------------------------------------------------------------------
# Week 4 — Kill the Switch.
# ---------------------------------------------------------------------------
add_subdirectory(labs/week04_kill_the_switch)

# ---------------------------------------------------------------------------
# Week 5 — Generic and Non-Generic, Side by Side.
# ---------------------------------------------------------------------------
add_subdirectory(labs/Week05/labs/week05_generic_side_by_side)

# ---------------------------------------------------------------------------
# Week 5 discussion — container timing harness.
# ---------------------------------------------------------------------------
add_executable(container_benchmark labs/Week05/container_benchmark.cpp)

# ---------------------------------------------------------------------------
# Week 6 — Two Traversals, One Tree.
# ---------------------------------------------------------------------------
set(WEEK06_TRAVERSALS_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/labs/Week06/labs/week06_two_traversals)

add_executable(two_traversals
    ${WEEK06_TRAVERSALS_DIR}/two_traversals.cpp
    ${WEEK06_TRAVERSALS_DIR}/traversals.cpp
    ${WEEK06_TRAVERSALS_DIR}/bestiary_tree.cpp)
target_include_directories(two_traversals PRIVATE ${WEEK06_TRAVERSALS_DIR})
target_link_libraries(two_traversals PRIVATE dd_sanitize_flags)

add_executable(two_traversals_tests
    ${WEEK06_TRAVERSALS_DIR}/tests.cpp
    ${WEEK06_TRAVERSALS_DIR}/traversals.cpp
    ${WEEK06_TRAVERSALS_DIR}/bestiary_tree.cpp)
target_include_directories(two_traversals_tests PRIVATE ${WEEK06_TRAVERSALS_DIR})
target_link_libraries(two_traversals_tests PRIVATE dd_sanitize_flags)

# ---------------------------------------------------------------------------
# Tests.
# ---------------------------------------------------------------------------
enable_testing()

add_executable(regression tests/regression.cpp)
target_link_libraries(regression PRIVATE dd_engine dd_sanitize_flags)

add_executable(build05_data_layer_tests tests/build05_data_layer.cpp)
target_link_libraries(build05_data_layer_tests PRIVATE dd_engine dd_sanitize_flags)

add_executable(build06_structures_tests tests/build06_structures.cpp)
target_link_libraries(build06_structures_tests PRIVATE dd_engine dd_sanitize_flags)

add_executable(build06_complexity_benchmark src/complexity_benchmark.cpp)
target_link_libraries(build06_complexity_benchmark PRIVATE dd_engine)

add_test(NAME encounter_resolves
         COMMAND regression encounter_resolves)

add_test(NAME loot_table_intact
         COMMAND regression loot_table_intact)

add_test(NAME roster_survives_reallocation
         COMMAND regression roster_survives_reallocation)

add_test(NAME build05_data_layer
         COMMAND build05_data_layer_tests)

add_test(NAME two_traversals
         COMMAND two_traversals_tests)

add_test(NAME build06_structures
         COMMAND build06_structures_tests)

# Leak detection is deliberately OFF for these three tests.
#
# Each test targets exactly one of the three seeded defects. This codebase
# leaks almost everything it allocates, and if leak reports failed these tests
# too you could not tell which problem you were looking at.
#
# The ownership half of Build 1 is checked separately, by running the game
# itself under the sanitizer:
#
#     ./build/course-debug/dungeon_delve --quiet
#
# That run must report no leaks and no invalid accesses before you submit.
set_tests_properties(encounter_resolves loot_table_intact roster_survives_reallocation
    PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0:abort_on_error=0"
        TIMEOUT 60)

# ---------------------------------------------------------------------------
# The front end (Build 7). The engine and its tests remain independent of Qt.
# ---------------------------------------------------------------------------
option(DD_BUILD_UI "Build the Qt front end (Build 7)" ON)

if(DD_BUILD_UI AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/ui/CMakeLists.txt)
    add_subdirectory(ui)
else()
    message(STATUS "dungeon-delve: front end not built (DD_BUILD_UI=${DD_BUILD_UI})")
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/ui/tests/port_tests.cpp)
    add_executable(port_tests
        ui/tests/port_tests.cpp
        ui/student_adapter.cpp)
    target_include_directories(port_tests PRIVATE include ui)
    target_link_libraries(port_tests PRIVATE dd_engine dd_sanitize_flags)
    add_test(NAME build07_port_contract COMMAND port_tests)
endif()
