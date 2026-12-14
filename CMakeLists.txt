cmake_minimum_required(VERSION 3.16)
project(CoreRelayStarter LANGUAGES C CXX)

option(RELAY_BUILD_WINDOW "Build the raylib starter window" ON)
set(RELAY_RAYLIB_SOURCE_DIR "" CACHE PATH "Optional path to an unpacked raylib source tree")

add_library(relay_support STATIC src/relay_support.cpp)
target_include_directories(relay_support PUBLIC include)
target_compile_features(relay_support PUBLIC cxx_std_17)

add_library(relay_core STATIC src/relay_core.cpp)
target_link_libraries(relay_core PUBLIC relay_support)

add_executable(task4_trace trace/task4_trace.cpp)
target_link_libraries(task4_trace PRIVATE relay_core)

add_executable(task6_trace trace/task6_trace.cpp)
target_link_libraries(task6_trace PRIVATE relay_core)

# console checks, no raylib needed
add_executable(relay_checks tests/checks.cpp)
target_link_libraries(relay_checks PRIVATE relay_core)

if(RELAY_BUILD_WINDOW)
    if(RELAY_RAYLIB_SOURCE_DIR)
        set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
        add_subdirectory("${RELAY_RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib")
    else()
        find_package(raylib CONFIG QUIET)
        if(NOT raylib_FOUND)
            # no local raylib, download 5.5
            include(FetchContent)
            set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
            FetchContent_Declare(raylib URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
            FetchContent_MakeAvailable(raylib)
        endif()
    endif()
    add_executable(core_relay src/main.cpp)
    target_link_libraries(core_relay PRIVATE relay_core raylib)
endif()
