# SixM Lua Runtime
# Based on FiveM's citizen.lua / Lua 5.4 with custom extensions

cmake_minimum_required(VERSION 3.25)

project(SixM_Lua LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Sources
# -----------------------------------------------------------------------------
set(LUA_SOURCES
    src/lua_runtime.cpp
    src/lua_state.cpp
    src/lua_natives.cpp
    src/lua_events.cpp
    src/lua_promise.cpp
    src/lua_resource.cpp
    src/lua_exports.cpp
    src/lua_debug.cpp
)

set(LUA_HEADERS
    include/sixm/scripting/lua/lua_runtime.hpp
    include/sixm/scripting/lua/lua_state.hpp
    include/sixm/scripting/lua/lua_natives.hpp
    include/sixm/scripting/lua/lua_events.hpp
    include/sixm/scripting/lua/lua_promise.hpp
    include/sixm/scripting/lua/lua_resource.hpp
    include/sixm/scripting/lua/lua_exports.hpp
    include/sixm/scripting/lua/lua_debug.hpp
    include/sixm/scripting/lua/six.lua.hpp
)

# -----------------------------------------------------------------------------
# Target
# -----------------------------------------------------------------------------
add_library(sixm_lua STATIC ${LUA_SOURCES} ${LUA_HEADERS})

target_include_directories(sixm_lua
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/scripting/lua>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${LUA_INCLUDE_DIRS}
)

target_link_libraries(sixm_lua PUBLIC
    sixm_shared
    sixm_scripting_api
    ${LUA_LIBRARIES}
)

target_compile_definitions(sixm_lua PRIVATE LUA_LIB)

# -----------------------------------------------------------------------------
# Six.lua (Standard Library) - Embedded as string
# -----------------------------------------------------------------------------
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/six_lua_gen.cpp
    COMMAND ${CMAKE_COMMAND} -E echo "// Auto-generated from six.lua" > ${CMAKE_CURRENT_BINARY_DIR}/six_lua_gen.cpp
    COMMAND ${CMAKE_COMMAND} -E echo "const char* SIX_LUA_SOURCE = " >> ${CMAKE_CURRENT_BINARY_DIR}/six_lua_gen.cpp
    COMMAND python3 ${CMAKE_SOURCE_DIR}/build/scripts/embed_lua.py ${CMAKE_CURRENT_SOURCE_DIR}/six.lua >> ${CMAKE_CURRENT_BINARY_DIR}/six_lua_gen.cpp
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/six.lua
    COMMENT "Embedding six.lua"
)

target_sources(sixm_lua PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/six_lua_gen.cpp)

# -----------------------------------------------------------------------------
# Install
# -----------------------------------------------------------------------------
install(TARGETS sixm_lua EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${LUA_HEADERS} DESTINATION include/sixm/scripting/lua)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/six.lua DESTINATION share/sixm/lua)