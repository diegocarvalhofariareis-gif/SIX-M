# SixM - GTA VI Multiplayer Framework
# Mirrors FiveM architecture for RAGE 9 / GTA VI
# Minimum CMake 3.25 for modern features

cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(SixM
    VERSION 0.1.0
    DESCRIPTION "GTA VI Multiplayer Framework - FiveM successor for RAGE 9"
    LANGUAGES CXX C
    HOMEPAGE_URL "https://sixm.example.com"
)

# -----------------------------------------------------------------------------
# Policies & Standards
# -----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# -----------------------------------------------------------------------------
# Build Configuration
# -----------------------------------------------------------------------------
option(SIXM_BUILD_CLIENT      "Build client module"        ON)
option(SIXM_BUILD_SERVER      "Build server module"        ON)
option(SIXM_BUILD_SHARED      "Build shared library"       ON)
option(SIXM_BUILD_SCRIPTING   "Build scripting runtimes"   ON)
option(SIXM_BUILD_TOOLS       "Build development tools"    ON)
option(SIXM_BUILD_TESTS       "Build tests"                OFF)
option(SIXM_ENABLE_ASAN       "Enable AddressSanitizer"    OFF)
option(SIXM_ENABLE_TSAN       "Enable ThreadSanitizer"     OFF)
option(SIXM_ENABLE_UBSAN      "Enable UndefinedBehaviorSan" OFF)
option(SIXM_STATIC_RUNTIME    "Use static CRT (Windows)"   OFF)
option(SIXM_USE_SYSTEM_DEPS   "Prefer system dependencies" OFF)

# -----------------------------------------------------------------------------
# Platform Detection
# -----------------------------------------------------------------------------
if(WIN32)
    set(SIXM_PLATFORM_WINDOWS 1)
    add_compile_definitions(SIXM_PLATFORM_WINDOWS=1)
    if(MSVC)
        set(SIXM_COMPILER_MSVC 1)
        add_compile_options(/W4 /permissive- /Zc:__cplusplus /Zc:inline /Zc:throwingNew)
    else()
        set(SIXM_COMPILER_GNU 1)
        add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type)
    endif()
elseif(UNIX AND APPLE)
    set(SIXM_PLATFORM_MACOS 1)
    add_compile_definitions(SIXM_PLATFORM_MACOS=1)
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(UNIX)
    set(SIXM_PLATFORM_LINUX 1)
    add_compile_definitions(SIXM_PLATFORM_LINUX=1)
    add_compile_options(-Wall -Wextra -Wpedantic -pthread)
endif()

# -----------------------------------------------------------------------------
# Sanitizers
# -----------------------------------------------------------------------------
if(SIXM_ENABLE_ASAN OR SIXM_ENABLE_TSAN OR SIXM_ENABLE_UBSAN)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address,undefined")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address,undefined")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address,undefined")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -fsanitize=address,undefined")
    if(SIXM_ENABLE_TSAN)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=thread")
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=thread")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=thread")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -fsanitize=thread")
    endif()
endif()

# -----------------------------------------------------------------------------
# Static Runtime (Windows)
# -----------------------------------------------------------------------------
if(WIN32 AND SIXM_STATIC_RUNTIME)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# -----------------------------------------------------------------------------
# Output Directories
# -----------------------------------------------------------------------------
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# -----------------------------------------------------------------------------
# FetchContent / Find Dependencies
# -----------------------------------------------------------------------------
include(cmake/dependencies.cmake)

# -----------------------------------------------------------------------------
# Subdirectories
# -----------------------------------------------------------------------------
add_subdirectory(core/shared)
add_subdirectory(core/scripting)
add_subdirectory(core/networking)
add_subdirectory(core/streaming)
add_subdirectory(core/security)

if(SIXM_BUILD_CLIENT)
    add_subdirectory(core/client)
endif()

if(SIXM_BUILD_SERVER)
    add_subdirectory(core/server)
endif()

if(SIXM_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(SIXM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# -----------------------------------------------------------------------------
# Install
# -----------------------------------------------------------------------------
include(cmake/install.cmake)

# -----------------------------------------------------------------------------
# CPack
# -----------------------------------------------------------------------------
include(cmake/cpack.cmake)