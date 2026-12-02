# SixM Launcher
# Auto-update, game detection, server browser, profile management

cmake_minimum_required(VERSION 3.25)

project(SixM_Launcher LANGUAGES CXX C)

# -----------------------------------------------------------------------------
// Sources
// -----------------------------------------------------------------------------
set(LAUNCHER_SOURCES
    src/launcher_main.cpp
    src/game_detector.cpp
    src/auto_updater.cpp
    src/server_browser.cpp
    src/profile_manager.cpp
    src/settings.cpp
    src/crash_reporter.cpp
)

set(LAUNCHER_HEADERS
    include/sixm/launcher/launcher.hpp
    include/sixm/launcher/game_detector.hpp
    include/sixm/launcher/auto_updater.hpp
    include/sixm/launcher/server_browser.hpp
    include/sixm/launcher/profile_manager.hpp
    include/sixm/launcher/settings.hpp
    include/sixm/launcher/crash_reporter.hpp
)

# -----------------------------------------------------------------------------
// Target
// -----------------------------------------------------------------------------
add_library(sixm_launcher STATIC ${LAUNCHER_SOURCES} ${LAUNCHER_HEADERS})

target_include_directories(sixm_launcher
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/launcher>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_launcher PUBLIC
    sixm_shared
    sixm_security
    ${OPENSSL_LIBRARIES}
    ${ZLIB_LIBRARIES}
)

# -----------------------------------------------------------------------------
// Launcher Executable (GUI - Windows) / CLI (Linux)
// -----------------------------------------------------------------------------
if(WIN32)
    add_executable(sixm-launcher WIN32 src/launcher_gui.cpp)
    target_link_libraries(sixm-launcher PRIVATE sixm_launcher)
    target_compile_definitions(sixm-launcher PRIVATE SIXM_LAUNCHER_GUI)
else()
    add_executable(sixm-launcher src/launcher_cli.cpp)
    target_link_libraries(sixm-launcher PRIVATE sixm_launcher)
endif()

# -----------------------------------------------------------------------------
// Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_launcher EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(TARGETS sixm-launcher RUNTIME DESTINATION bin)
install(FILES ${LAUNCHER_HEADERS} DESTINATION include/sixm/launcher)