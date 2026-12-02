# SixM Server
# Dedicated server, game loop, database, admin, resources

cmake_minimum_required(VERSION 3.25)

project(SixM_Server LANGUAGES CXX C)

# -----------------------------------------------------------------------------
// Sources
// -----------------------------------------------------------------------------
set(SERVER_SOURCES
    src/server_main.cpp
    src/game_loop.cpp
    src/database.cpp
    src/admin.cpp
    src/resource_manager.cpp
    src/player_manager.cpp
    src/console.cpp
    src/rcon.cpp
    src/metrics.cpp
)

set(SERVER_HEADERS
    include/sixm/server/server.hpp
    include/sixm/server/game_loop.hpp
    include/sixm/server/database.hpp
    include/sixm/server/admin.hpp
    include/sixm/server/resource_manager.hpp
    include/sixm/server/player_manager.hpp
    include/sixm/server/console.hpp
    include/sixm/server/rcon.hpp
    include/sixm/server/metrics.hpp
)

# -----------------------------------------------------------------------------
// Target
// -----------------------------------------------------------------------------
add_library(sixm_server STATIC ${SERVER_SOURCES} ${SERVER_HEADERS})

target_include_directories(sixm_server
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/server>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_server PUBLIC
    sixm_shared
    sixm_scripting
    sixm_networking
    sixm_streaming
    sixm_security
)

# -----------------------------------------------------------------------------
// Server Executable
// -----------------------------------------------------------------------------
add_executable(sixm-server src/server_entry.cpp)
target_link_libraries(sixm-server PRIVATE sixm_server)

# -----------------------------------------------------------------------------
// Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_server EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(TARGETS sixm-server RUNTIME DESTINATION bin)
install(FILES ${SERVER_HEADERS} DESTINATION include/sixm/server)