cmake_minimum_required(VERSION 3.28)
project(WasserSimulation VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Ausgabe aller Executables in build/<preset>/bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ---------------------------------------------------------------------------
# Abhaengigkeiten: SFML 3 wird automatisch heruntergeladen und statisch gebaut,
# es muss also nichts manuell installiert werden.
# ---------------------------------------------------------------------------
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
set(SFML_BUILD_AUDIO   OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# ---------------------------------------------------------------------------
# Gemeinsame Compiler-Optionen
# ---------------------------------------------------------------------------
add_library(watersim_options INTERFACE)
if(MSVC)
    target_compile_options(watersim_options INTERFACE /W4 /permissive- /utf-8 $<$<CONFIG:Release>:/O2 /fp:fast>)
else()
    target_compile_options(watersim_options INTERFACE -Wall -Wextra -Wpedantic $<$<CONFIG:Release>:-O3>)
endif()

# ---------------------------------------------------------------------------
# Simulationskern (ohne SFML, dadurch auch headless test-/benchmarkbar)
# ---------------------------------------------------------------------------
add_library(watersim_core STATIC
    src/sim/Simulation.cpp
    src/sim/SpatialGrid.cpp)
target_include_directories(watersim_core PUBLIC src)
target_link_libraries(watersim_core PUBLIC watersim_options)

# ---------------------------------------------------------------------------
# Desktop-Anwendung
# ---------------------------------------------------------------------------
add_executable(WasserSimulation
    src/main.cpp
    src/app/App.cpp
    src/app/Renderer.cpp)
target_link_libraries(WasserSimulation PRIVATE watersim_core SFML::Graphics)

# ---------------------------------------------------------------------------
# Headless-Benchmark: laeuft die Simulation ohne Fenster und gibt Kennzahlen aus
# ---------------------------------------------------------------------------
add_executable(sim_headless tools/headless_benchmark.cpp)
target_link_libraries(sim_headless PRIVATE watersim_core)

# Visual Studio: Anwendung als Startprojekt setzen
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT WasserSimulation)
