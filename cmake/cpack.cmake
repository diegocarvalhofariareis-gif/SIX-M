# SixM CPack Configuration
# Creates installers and packages for distribution

include(InstallRequiredSystemLibraries)

# -----------------------------------------------------------------------------
# Basic Package Info
// -----------------------------------------------------------------------------
set(CPACK_PACKAGE_NAME "SixM")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_DESCRIPTION "SixM - GTA VI Multiplayer Framework")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "FiveM successor for GTA VI / RAGE 9")
set(CPACK_PACKAGE_VENDOR "SixM Project")
set(CPACK_PACKAGE_CONTACT "dev@sixm.dev")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "SixM")

# -----------------------------------------------------------------------------
# License & Readme
// -----------------------------------------------------------------------------
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md")
set(CPACK_RESOURCE_FILE_WELCOME "${CMAKE_SOURCE_DIR}/docs/WELCOME.md")

# -----------------------------------------------------------------------------
# Installer Icon & Bitmap (Windows)
// -----------------------------------------------------------------------------
if(WIN32)
    set(CPACK_NSIS_INSTALL_ROOT "${CPACK_PACKAGE_INSTALL_DIRECTORY}")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/assets/sixm.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_SOURCE_DIR}/assets/sixm.ico")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin/sixm-launcher.exe")
    set(CPACK_NSIS_HELP_LINK "https://sixm.dev/docs")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://sixm.dev")
    set(CPACK_NSIS_CONTACT "dev@sixm.dev")
    set(CPACK_NSIS_DISPLAY_NAME "${CPACK_PACKAGE_NAME} ${CPACK_PACKAGE_VERSION}")
    set(CPACK_NSIS_COMPRESSOR "zstd")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH ON)
    set(CPACK_NSIS_CREATE_ICONS_EXTRA "
        CreateShortCut \"\$SMPROGRAMS\\SixM\\SixM Launcher.lnk\" \"\$INSTDIR\\bin\\sixm-launcher.exe\"
        CreateShortCut \"\$SMPROGRAMS\\SixM\\SixM Server.lnk\" \"\$INSTDIR\\bin\\sixm-server.exe\"
        CreateShortCut \"\$SMPROGRAMS\\SixM\\Uninstall.lnk\" \"\$INSTDIR\\Uninstall.exe\"
    ")
    set(CPACK_NSIS_DELETE_ICONS_EXTRA "
        Delete \"\$SMPROGRAMS\\SixM\\SixM Launcher.lnk\"
        Delete \"\$SMPROGRAMS\\SixM\\SixM Server.lnk\"
        Delete \"\$SMPROGRAMS\\SixM\\Uninstall.lnk\"
        RMDir \"\$SMPROGRAMS\\SixM\"
    ")
    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
        # Create config directory
        CreateDirectory \"\$INSTDIR\\server-data\"
        CreateDirectory \"\$INSTDIR\\server-data\\resources\"
        CreateDirectory \"\$INSTDIR\\logs\"
        CreateDirectory \"\$INSTDIR\\cache\"
        CreateDirectory \"\$INSTDIR\\crashdumps\"
    ")
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
        # Optionally preserve server-data
        # Delete \"\$INSTDIR\\server-data\\*\" (commented out)
    ")
endif()

# -----------------------------------------------------------------------------
# Windows Installer (WiX) - Alternative to NSIS
// -----------------------------------------------------------------------------
if(WIN32 AND CPACK_WIX_INSTALLER)
    set(CPACK_WIX_PRODUCT_ICON "${CMAKE_SOURCE_DIR}/assets/sixm.ico")
    set(CPACK_WIX_UPGRADE_GUID "YOUR-UPGRADE-GUID-HERE")
    set(CPACK_WIX_LICENSE_RTF "${CMAKE_SOURCE_DIR}/LICENSE.rtf")
    set(CPACK_WIX_CULTURES "en-US")
    set(CPACK_WIX_PROGRAM_MENU_FOLDER "SixM")
    set(CPACK_WIX_SKIP_PROGRAM_FOLDER OFF)
endif()

# -----------------------------------------------------------------------------
# Linux Packages (DEB/RPM)
// -----------------------------------------------------------------------------
if(UNIX AND NOT APPLE)
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "SixM Project <dev@sixm.dev>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "games")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.31), libstdc++6 (>= 11), libssl3, libenet7, zlib1g")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "sqlite3, mariadb-client | postgresql-client")
    set(CPACK_DEBIAN_PACKAGE_SUGGESTS "docker.io")
    set(CPACK_DEBIAN_ARCHITECTURE "amd64")

    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
    set(CPACK_RPM_PACKAGE_GROUP "Applications/Games")
    set(CPACK_RPM_PACKAGE_VENDOR "SixM Project")
    set(CPACK_RPM_PACKAGE_URL "https://sixm.dev")
    set(CPACK_RPM_PACKAGE_REQUIRES "libc.so.6()(64bit), libstdc++.so.6()(64bit), libssl.so.3()(64bit), libenet.so.7()(64bit), libz.so.1()(64bit)")
    set(CPACK_RPM_PACKAGE_SUGGESTS "sqlite3, mariadb, postgresql, docker")
endif()

# -----------------------------------------------------------------------------
# macOS Package (DragNDrop)
// -----------------------------------------------------------------------------
if(APPLE)
    set(CPACK_DMG_VOLUME_NAME "SixM ${PROJECT_VERSION}")
    set(CPACK_DMG_FORMAT "UDZO")
    set(CPACK_DMG_BACKGROUND_IMAGE "${CMAKE_SOURCE_DIR}/assets/dmg_background.png")
    set(CPACK_DMG_DS_STORE "${CMAKE_SOURCE_DIR}/assets/dmg_ds_store")
endif()

# -----------------------------------------------------------------------------
# Archive Generators (ZIP, TGZ, TBZ2)
// -----------------------------------------------------------------------------
set(CPACK_GENERATOR "ZIP;TGZ")
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

# -----------------------------------------------------------------------------
# Component-Based Packaging
// -----------------------------------------------------------------------------
set(CPACK_COMPONENTS_ALL
    "Runtime"
    "Development"
    "Server"
    "Client"
    "Launcher"
    "Resources"
    "Documentation"
)

set(CPACK_COMPONENT_RUNTIME_DISPLAY_NAME "SixM Runtime (Required)")
set(CPACK_COMPONENT_RUNTIME_DESCRIPTION "Core libraries and binaries required to run SixM")
set(CPACK_COMPONENT_RUNTIME_REQUIRED ON)

set(CPACK_COMPONENT_DEVELOPMENT_DISPLAY_NAME "Development Headers & Libraries")
set(CPACK_COMPONENT_DEVELOPMENT_DESCRIPTION "C++ headers, CMake config, and static libraries for building resources")
set(CPACK_COMPONENT_DEVELOPMENT_DEPENDS "Runtime")

set(CPACK_COMPONENT_SERVER_DISPLAY_NAME "Dedicated Server")
set(CPACK_COMPONENT_SERVER_DESCRIPTION "SixM dedicated server binaries and configs")
set(CPACK_COMPONENT_SERVER_DEPENDS "Runtime")

set(CPACK_COMPONENT_CLIENT_DISPLAY_NAME "Client")
set(CPACK_COMPONENT_CLIENT_DESCRIPTION "SixM client binaries and game hook")
set(CPACK_COMPONENT_CLIENT_DEPENDS "Runtime")

set(CPACK_COMPONENT_LAUNCHER_DISPLAY_NAME "Launcher & Tools")
set(CPACK_COMPONENT_LAUNCHER_DESCRIPTION "SixM Launcher with auto-update, server browser, profile management")
set(CPACK_COMPONENT_LAUNCHER_DEPENDS "Runtime")

set(CPACK_COMPONENT_RESOURCES_DISPLAY_NAME "Example Resources")
set(CPACK_COMPONENT_RESOURCES_DESCRIPTION "Example resources and system resources")
set(CPACK_COMPONENT_RESOURCES_DEPENDS "Runtime")

set(CPACK_COMPONENT_DOCUMENTATION_DISPLAY_NAME "Documentation")
set(CPACK_COMPONENT_DOCUMENTATION_DESCRIPTION "API reference, guides, and specifications")
set(CPACK_COMPONENT_DOCUMENTATION_DEPENDS "")

# Assign components to install targets
set(CMAKE_INSTALL_COMPONENT_RUNTIME "Runtime")
set(CMAKE_INSTALL_COMPONENT_DEVELOPMENT "Development")
set(CMAKE_INSTALL_COMPONENT_SERVER "Server")
set(CMAKE_INSTALL_COMPONENT_CLIENT "Client")
set(CMAKE_INSTALL_COMPONENT_LAUNCHER "Launcher")
set(CMAKE_INSTALL_COMPONENT_RESOURCES "Resources")
set(CMAKE_INSTALL_COMPONENT_DOCUMENTATION "Documentation")

# -----------------------------------------------------------------------------
# Component Groups
// -----------------------------------------------------------------------------
set(CPACK_COMPONENT_GROUPS "Core;Tools;Extras")
set(CPACK_COMPONENT_GROUP_CORE_COMPONENTS "Runtime;Server;Client")
set(CPACK_COMPONENT_GROUP_TOOLS_COMPONENTS "Launcher;Development")
set(CPACK_COMPONENT_GROUP_EXTRAS_COMPONENTS "Resources;Documentation")

# -----------------------------------------------------------------------------
# Include CPack
// -----------------------------------------------------------------------------
include(CPack)