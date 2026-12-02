# SixM JavaScript/TypeScript Runtime (QuickJS)
# Mirrors FiveM's JS runtime but using QuickJS for lightweight embedding

cmake_minimum_required(VERSION 3.25)

project(SixM_JS LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Sources
# -----------------------------------------------------------------------------
set(JS_SOURCES
    src/js_runtime.cpp
    src/js_context.cpp
    src/js_value.cpp
    src/js_promise.cpp
    src/js_module.cpp
    src/js_natives.cpp
    src/js_events.cpp
    src/js_exports.cpp
    src/js_typescript.cpp
)

set(JS_HEADERS
    include/sixm/scripting/js/js_runtime.hpp
    include/sixm/scripting/js/js_context.hpp
    include/sixm/scripting/js/js_value.hpp
    include/sixm/scripting/js/js_promise.hpp
    include/sixm/scripting/js/js_module.hpp
    include/sixm/scripting/js/js_natives.hpp
    include/sixm/scripting/js/js_events.hpp
    include/sixm/scripting/js/js_exports.hpp
    include/sixm/scripting/js/js_typescript.hpp
)

# -----------------------------------------------------------------------------
# Target
# -----------------------------------------------------------------------------
add_library(sixm_js STATIC ${JS_SOURCES} ${JS_HEADERS})

target_include_directories(sixm_js
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/scripting/js>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${QUICKJS_INCLUDE_DIRS}
)

target_link_libraries(sixm_js PUBLIC
    sixm_shared
    sixm_scripting_api
    ${QUICKJS_LIBRARIES}
)

# -----------------------------------------------------------------------------
# TypeScript Standard Library (Embedded)
// -----------------------------------------------------------------------------
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/six_ts_gen.cpp
    COMMAND python3 ${CMAKE_SOURCE_DIR}/build/scripts/embed_ts.py ${CMAKE_CURRENT_SOURCE_DIR}/six.ts >> ${CMAKE_CURRENT_BINARY_DIR}/six_ts_gen.cpp
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/six.ts
    COMMENT "Embedding six.ts"
)

target_sources(sixm_js PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/six_ts_gen.cpp)

# -----------------------------------------------------------------------------
# Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_js EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${JS_HEADERS} DESTINATION include/sixm/scripting/js)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/six.ts DESTINATION share/sixm/js)