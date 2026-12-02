# SixM Install Configuration
# Handles installation of libraries, headers, binaries, resources, and configs

# -----------------------------------------------------------------------------
# Install Export Set
# -----------------------------------------------------------------------------
install(EXPORT SixMTargets
    FILE SixMTargets.cmake
    NAMESPACE SixM::
    DESTINATION lib/cmake/SixM
)

# -----------------------------------------------------------------------------
# Install Config File
# -----------------------------------------------------------------------------
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/SixMConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/SixMConfig.cmake
    @ONLY
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/SixMConfig.cmake
    DESTINATION lib/cmake/SixM
)

# -----------------------------------------------------------------------------
# Install Version File
# -----------------------------------------------------------------------------
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/SixMConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/SixMConfigVersion.cmake
    DESTINATION lib/cmake/SixM
)

# -----------------------------------------------------------------------------
# Install Headers (already done in subdirectories)
# -----------------------------------------------------------------------------
# Additional common headers
install(DIRECTORY include/sixm
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

# -----------------------------------------------------------------------------
# Install Resources (System Resources)
// -----------------------------------------------------------------------------
install(DIRECTORY ${CMAKE_SOURCE_DIR}/resources/[system]
    DESTINATION share/sixm/resources
    FILES_MATCHING
        PATTERN "*.lua"
        PATTERN "*.js"
        PATTERN "*.ts"
        PATTERN "*.json"
        PATTERN "*.cfg"
        PATTERN "*.lua.manifest"
)

# -----------------------------------------------------------------------------
# Install Standalone Resources (Examples)
// -----------------------------------------------------------------------------
install(DIRECTORY ${CMAKE_SOURCE_DIR}/resources/standalone
    DESTINATION share/sixm/examples
    FILES_MATCHING
        PATTERN "*.lua"
        PATTERN "*.js"
        PATTERN "*.ts"
        PATTERN "*.json"
        PATTERN "*.cfg"
        PATTERN "*.lua.manifest"
        PATTERN "*.md"
)

# -----------------------------------------------------------------------------
# Install Configuration Templates
// -----------------------------------------------------------------------------
install(FILES
    ${CMAKE_SOURCE_DIR}/server.cfg.example
    ${CMAKE_SOURCE_DIR}/client.cfg.example
    DESTINATION share/sixm/config
)

# -----------------------------------------------------------------------------
# Install Documentation
// -----------------------------------------------------------------------------
install(DIRECTORY ${CMAKE_SOURCE_DIR}/docs
    DESTINATION share/sixm/docs
    FILES_MATCHING
        PATTERN "*.md"
        PATTERN "*.html"
        PATTERN "*.css"
        PATTERN "*.js"
        PATTERN "*.png"
        PATTERN "*.svg"
)

# -----------------------------------------------------------------------------
# Install License
// -----------------------------------------------------------------------------
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE
    DESTINATION share/sixm
)

# -----------------------------------------------------------------------------
# Install CMake Modules
// -----------------------------------------------------------------------------
install(DIRECTORY ${CMAKE_SOURCE_DIR}/cmake
    DESTINATION share/sixm/cmake
    FILES_MATCHING PATTERN "*.cmake"
    PATTERN ".git*" EXCLUDE
)

# -----------------------------------------------------------------------------
# Install Scripts
// -----------------------------------------------------------------------------
install(DIRECTORY ${CMAKE_SOURCE_DIR}/build/scripts
    DESTINATION share/sixm/scripts
    FILES_MATCHING PATTERN "*.py" PATTERN "*.sh" PATTERN "*.bat"
)

# -----------------------------------------------------------------------------
# Platform-Specific Install
// -----------------------------------------------------------------------------
if(WIN32)
    # Install Visual C++ Redistributable (if needed)
    # install(FILES ${CMAKE_SOURCE_DIR}/redist/vc_redist.x64.exe
    #     DESTINATION bin
    # )

    # Install PDBs for debugging
    install(FILES $<TARGET_PDB_FILE:sixm_shared>
            $<TARGET_PDB_FILE:sixm_client>
            $<TARGET_PDB_FILE:sixm_server>
            $<TARGET_PDB_FILE:sixm_launcher>
        DESTINATION bin
        CONFIGURATIONS Release RelWithDebInfo
    )
endif()

# -----------------------------------------------------------------------------
# Install Runtime Dependencies (DLLs on Windows)
// -----------------------------------------------------------------------------
if(WIN32)
    # Copy required DLLs to bin/
    install(CODE "
        file(GLOB DLL_FILES \"${CMAKE_BINARY_DIR}/bin/*.dll\")
        file(INSTALL ${DLL_FILES} DESTINATION bin)
    ")
endif()

# -----------------------------------------------------------------------------
# Uninstall Target
// -----------------------------------------------------------------------------
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/uninstall.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/uninstall.cmake
    @ONLY
)

add_custom_target(uninstall
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/uninstall.cmake
    COMMENT "Uninstalling SixM"
)