# SixM Shared Library
# Common types, utilities, and interfaces used by both client and server

cmake_minimum_required(VERSION 3.25)

project(SixM_Shared LANGUAGES CXX)

# -----------------------------------------------------------------------------
# Sources
# -----------------------------------------------------------------------------
set(SHARED_SOURCES
    src/types.cpp
    src/guid.cpp
    src/hash.cpp
    src/time.cpp
    src/logging.cpp
    src/config.cpp
    src/fs.cpp
    src/memory.cpp
    src/string_utils.cpp
    src/json.cpp
    src/protobuf_utils.cpp
)

set(SHARED_HEADERS
    include/sixm/types.hpp
    include/sixm/guid.hpp
    include/sixm/hash.hpp
    include/sixm/time.hpp
    include/sixm/logging.hpp
    include/sixm/config.hpp
    include/sixm/fs.hpp
    include/sixm/memory.hpp
    include/sixm/string_utils.hpp
    include/sixm/json.hpp
    include/sixm/protobuf_utils.hpp
    include/sixm/exports.h
)

# -----------------------------------------------------------------------------
# Target
# -----------------------------------------------------------------------------
add_library(sixm_shared STATIC ${SHARED_SOURCES} ${SHARED_HEADERS})

target_include_directories(sixm_shared
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_shared PUBLIC
    rapidjson
    spdlog
    fmt::fmt
    ${PROTOBUF_LIBRARIES}
    ${ZLIB_LIBRARIES}
)

target_compile_definitions(sixm_shared
    PUBLIC
        SIXM_SHARED_EXPORTS
    PRIVATE
        SPDLOG_COMPILED_LIB
)

# -----------------------------------------------------------------------------
# Generated Headers (Protobuf)
# -----------------------------------------------------------------------------
# Protobuf definitions for shared types
set(PROTO_FILES
    proto/sixm/shared/types.proto
    proto/sixm/shared/vector.proto
    proto/sixm/shared/entity.proto
)

protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
target_sources(sixm_shared PRIVATE ${PROTO_SRCS})
target_include_directories(sixm_shared PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/proto)

# -----------------------------------------------------------------------------
# Install
# -----------------------------------------------------------------------------
install(TARGETS sixm_shared
    EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
    INCLUDES DESTINATION include
)

install(FILES ${SHARED_HEADERS}
    DESTINATION include/sixm
)

install(FILES ${PROTO_FILES}
    DESTINATION include/sixm/proto
)