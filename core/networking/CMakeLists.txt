# SixM Networking (OneSync v2)
# Reliable UDP (ENet) + State Bags + Entity Sync + RPC

cmake_minimum_required(VERSION 3.25)

project(SixM_Networking LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Sources
# -----------------------------------------------------------------------------
set(NET_SOURCES
    src/network_manager.cpp
    src/packet.cpp
    src/connection.cpp
    src/channel.cpp
    src/state_bag.cpp
    src/entity_sync.cpp
    src/rpc.cpp
    src/voice.cpp
    src/bandwidth.cpp
    src/encryption.cpp
    src/nat_punchthrough.cpp
)

set(NET_HEADERS
    include/sixm/networking/network_manager.hpp
    include/sixm/networking/packet.hpp
    include/sixm/networking/connection.hpp
    include/sixm/networking/channel.hpp
    include/sixm/networking/state_bag.hpp
    include/sixm/networking/entity_sync.hpp
    include/sixm/networking/rpc.hpp
    include/sixm/networking/voice.hpp
    include/sixm/networking/bandwidth.hpp
    include/sixm/networking/encryption.hpp
    include/sixm/networking/nat_punchthrough.hpp
    include/sixm/networking/message_ids.hpp
    include/sixm/networking/onesync.hpp
)

# -----------------------------------------------------------------------------
# Target
# -----------------------------------------------------------------------------
add_library(sixm_networking STATIC ${NET_SOURCES} ${NET_HEADERS})

target_include_directories(sixm_networking
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/networking>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_networking PUBLIC
    sixm_shared
    ${ENET_LIBRARIES}
    ${OPENSSL_LIBRARIES}
    ${PROTOBUF_LIBRARIES}
)

# -----------------------------------------------------------------------------
# Protobuf Definitions for Network Messages
# -----------------------------------------------------------------------------
set(NET_PROTO_FILES
    proto/sixm/network/packet.proto
    proto/sixm/network/state_bag.proto
    proto/sixm/network/entity_sync.proto
    proto/sixm/network/rpc.proto
    proto/sixm/network/voice.proto
)

protobuf_generate_cpp(NET_PROTO_SRCS NET_PROTO_HDRS ${NET_PROTO_FILES})
target_sources(sixm_networking PRIVATE ${NET_PROTO_SRCS})
target_include_directories(sixm_networking PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/proto)

# -----------------------------------------------------------------------------
# Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_networking EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${NET_HEADERS} DESTINATION include/sixm/networking)
install(FILES ${NET_PROTO_FILES} DESTINATION include/sixm/networking/proto)