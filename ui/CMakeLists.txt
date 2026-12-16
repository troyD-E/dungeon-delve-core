# ===========================================================================
# ui/CMakeLists.txt -- the front end, built only when Qt is available.
#
# QUIET, not REQUIRED, on purpose. A clone of this repository must configure
# and build on a machine with no Qt installed -- a grader's, a classmate's, a
# CI runner's -- and get the engine and all its tests. Only the window is
# skipped. If this said REQUIRED, a missing Qt would fail the whole project
# and the engine-only guarantee would be a claim rather than a fact.
# ===========================================================================
find_package(Qt6 6.2 COMPONENTS Widgets QUIET)

if(NOT Qt6_FOUND)
    message(STATUS "dungeon-delve: Qt6 Widgets not found -- front end skipped.")
    message(STATUS "              The engine, its tests and port_tests still build.")
    message(STATUS "              Install Qt 6 and reconfigure to get the window;")
    message(STATUS "              see ui/README.md for your platform.")
    return()
endif()

message(STATUS "dungeon-delve: Qt ${Qt6_VERSION} found -- building the front end.")

# AUTOMOC runs Qt's meta-object compiler over anything with Q_OBJECT in it,
# which MainWindow has. Without this the link fails on MainWindow's vtable.
set(CMAKE_AUTOMOC ON)

add_executable(dungeon_delve_ui
    main.cpp
    MainWindow.cpp
    student_adapter.cpp)

target_include_directories(dungeon_delve_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include)

# dd_engine, because student_adapter.cpp talks to your engine. Qt6::Widgets,
# because the window does. Note which target gets which: the engine library
# has no Qt dependency and must never acquire one.
target_link_libraries(dungeon_delve_ui PRIVATE
    dd_engine
    Qt6::Widgets)

# The sanitizers are deliberately NOT linked into the UI target.
#
# ASan and LeakSanitizer report a great deal from inside Qt's own allocation
# and plugin loading that you did not cause and cannot fix, and a student
# chasing those instead of their own bugs is a bad week. Your engine is still
# built with sanitizers under course-debug; the engine-only preset is where
# you run the clean, instrumented tests that Build 7 asks you to paste into
# UI.md.
