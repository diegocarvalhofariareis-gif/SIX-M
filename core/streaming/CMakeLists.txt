# SixM Asset Streaming System
# GTA VI Asset Formats (.yft2, .ydr2, .ytd2, .ymt2, .ymap2, .ytyp2)

cmake_minimum_required(VERSION 3.25)

project(SixM_Streaming LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Sources
// -----------------------------------------------------------------------------
set(STREAM_SOURCES
    src/stream_manager.cpp
    src/asset_cache.cpp
    src/asset_loader.cpp
    src/format_yft2.cpp
    src/format_ydr2.cpp
    src/format_ytd2.cpp
    src/format_ymt2.cpp
    src/format_ymap2.cpp
    src/format_ytyp2.cpp
    src/format_rpf2.cpp
    src/format_sixm.cpp
    src/lod_manager.cpp
    src/texture_streaming.cpp
    src/collision_streaming.cpp
    src/navmesh_streaming.cpp
)

set(STREAM_HEADERS
    include/sixm/streaming/stream_manager.hpp
    include/sixm/streaming/asset_cache.hpp
    include/sixm/streaming/asset_loader.hpp
    include/sixm/streaming/formats.hpp
    include/sixm/streaming/lod_manager.hpp
    include/sixm/streaming/texture_streaming.hpp
    include/sixm/streaming/collision_streaming.hpp
    include/sixm/streaming/navmesh_streaming.hpp
    include/sixm/streaming/sixm_package.hpp
)

# -----------------------------------------------------------------------------
# Target
// -----------------------------------------------------------------------------
add_library(sixm_streaming STATIC ${STREAM_SOURCES} ${STREAM_HEADERS})

target_include_directories(sixm_streaming
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/streaming>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_streaming PUBLIC
    sixm_shared
    sixm_networking
    ${ZLIB_LIBRARIES}
    ${OPENSSL_LIBRARIES}
)

# -----------------------------------------------------------------------------
// Protobuf for Asset Manifests
// -----------------------------------------------------------------------------
set(STREAM_PROTO_FILES
    proto/sixm/streaming/asset.proto
    proto/sixm/streaming/manifest.proto
    proto/sixm/streaming/lod.proto
)

protobuf_generate_cpp(STREAM_PROTO_SRCS STREAM_PROTO_HDRS ${STREAM_PROTO_FILES})
target_sources(sixm_streaming PRIVATE ${STREAM_PROTO_SRCS})
target_include_directories(sixm_streaming PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/proto)

# -----------------------------------------------------------------------------
// Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_streaming EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${STREAM_HEADERS} DESTINATION include/sixm/streaming)
install(FILES ${STREAM_PROTO_FILES} DESTINATION include/sixm/streaming/proto)