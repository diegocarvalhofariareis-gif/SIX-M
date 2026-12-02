# SixM Scripting Runtimes
# Lua 5.4, QuickJS (JS/TS), WASM (future)

cmake_minimum_required(VERSION 3.25)

project(SixM_Scripting LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Lua Runtime
# -----------------------------------------------------------------------------
add_subdirectory(lua)

# -----------------------------------------------------------------------------
# QuickJS Runtime (JavaScript/TypeScript)
# -----------------------------------------------------------------------------
add_subdirectory(js)

# -----------------------------------------------------------------------------
# WASM Runtime (Future - for portable scripts)
# -----------------------------------------------------------------------------
add_subdirectory(wasm)

# -----------------------------------------------------------------------------
# Scripting API (Common interface for all runtimes)
# -----------------------------------------------------------------------------
add_library(sixm_scripting_api INTERFACE)
target_include_directories(sixm_scripting_api INTERFACE include)

# -----------------------------------------------------------------------------
# Install
# -----------------------------------------------------------------------------
install(DIRECTORY include/sixm/scripting DESTINATION include)