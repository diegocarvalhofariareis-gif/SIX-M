# SixM Security Module
# Anti-cheat, Sandbox, Signatures, Encryption

cmake_minimum_required(VERSION 3.25)

project(SixM_Security LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# Sources
// -----------------------------------------------------------------------------
set(SEC_SOURCES
    src/anti_cheat.cpp
    src/sandbox.cpp
    src/signature.cpp
    src/encryption.cpp
    src/integrity.cpp
    src/obfuscation.cpp
    src/rate_limiter.cpp
)

set(SEC_HEADERS
    include/sixm/security/anti_cheat.hpp
    include/sixm/security/sandbox.hpp
    include/sixm/security/signature.hpp
    include/sixm/security/encryption.hpp
    include/sixm/security/integrity.hpp
    include/sixm/security/obfuscation.hpp
    include/sixm/security/rate_limiter.hpp
)

# -----------------------------------------------------------------------------
# Target
// -----------------------------------------------------------------------------
add_library(sixm_security STATIC ${SEC_SOURCES} ${SEC_HEADERS})

target_include_directories(sixm_security
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/sixm/security>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(sixm_security PUBLIC
    sixm_shared
    ${OPENSSL_LIBRARIES}
    ${ZLIB_LIBRARIES}
)

# -----------------------------------------------------------------------------
// Install
// -----------------------------------------------------------------------------
install(TARGETS sixm_security EXPORT SixMTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${SEC_HEADERS} DESTINATION include/sixm/security)