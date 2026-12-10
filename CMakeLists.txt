cmake_minimum_required(VERSION 3.20)

cmake_policy(SET CMP0091 NEW)

project(FixBot VERSION 1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "FixBot fonctionne uniquement sous Windows.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Utilise le runtime C/C++ statique pour limiter les dependances a livrer.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(FixBot WIN32
    src/main.cpp
    src/core/DiagnosticService.cpp
    src/core/SystemInfo.cpp
    src/modules/RamScanner.cpp
    src/modules/StartupScanner.cpp
    src/modules/DriverScanner.cpp
    src/modules/TempScanner.cpp
    src/modules/Repair.cpp
    src/modules/AdviceEngine.cpp
    src/modules/HistoryStore.cpp
)

target_compile_definitions(FixBot PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

if(MSVC)
    target_compile_options(FixBot PRIVATE /utf-8 /W4)
endif()

target_link_libraries(FixBot PRIVATE
    user32
    psapi
    advapi32
    setupapi
    shell32
    comctl32
)
