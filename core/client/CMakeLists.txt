# SixM Client
# Game hook, renderer integration, input, audio, NUI

cmake_minimum_required(VERSION 3.25)

project(SixM_Client LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Sources
// -----------------------------------------------------------------------------
set(CLIENT_SOURCES
    src/client_main.cpp
    src/game_hook.cpp
    src/renderer.cpp
    src/input.cpp
    src/audio.cpp
    src/nui.cpp
    src/overlay.cpp
    src/crash_handler.cpp
)

set(CLIENT_HEADERS
    include/sixm/client/client.hpp
    include/sixm/client/game_hook.hpp
    include/sixm/client/renderer.hpp
    include/sixm/client/input.hpp
    include/sixm/client/audio.hpp
    include/sixm/client/nui.hpp
    include/sixm/client/overlay.hpp
    include/sixm/client/crash_handler.hpp
)

# -----------------------------------------------------------------------------
# Target
// -----------------------------------------------------------------------------
add_library(sixm_client STATIC ${CLIENT_SOURCES} ${CLIENT_HEADERS})

target_include_directories(sixm_client
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/client>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_client PUBLIC
    sixm_shared
    sixm_scripting
    sixm_networking
    sixm_streaming
    sixm_security
)

# -----------------------------------------------------------------------------
// Client Executable
// -----------------------------------------------------------------------------
add_executable(sixm-client src/client_entry.cpp)
target_link_libraries(sixm-client PRIVATE sixm_client)

# -----------------------------------------------------------------------------
// Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_client EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(TARGETS sixm-client RUNTIME DESTINATION bin)
install(FILES ${CLIENT_HEADERS} DESTINATION include/sixm/client)