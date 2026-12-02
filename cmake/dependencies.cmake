# SixM Dependency Management
# Uses FetchContent for vendor deps, find_package for system deps

include(FetchContent)

# -----------------------------------------------------------------------------
# Lua 5.4 (Scripting Runtime)
# -----------------------------------------------------------------------------
if(SIXM_USE_SYSTEM_DEPS)
    find_package(Lua 5.4 REQUIRED)
    set(LUA_LIBRARIES ${LUA_LIBRARY})
    set(LUA_INCLUDE_DIRS ${LUA_INCLUDE_DIR})
else()
    FetchContent_Declare(
        lua
        GIT_REPOSITORY https://github.com/lua/lua.git
        GIT_TAG        v5.4.7
        SOURCE_SUBDIR  src
    )
    FetchContent_MakeAvailable(lua)
    add_library(lua STATIC ${lua_SOURCE_DIR}/*.c)
    target_include_directories(lua PUBLIC ${lua_SOURCE_DIR})
    target_compile_definitions(lua PUBLIC LUA_USE_APICHECK=0 LUA_COMPAT_5_3=1)
    set(LUA_LIBRARIES lua)
    set(LUA_INCLUDE_DIRS ${lua_SOURCE_DIR})
endif()

# -----------------------------------------------------------------------------
# V8 / QuickJS (JS/TS Runtime)
# -----------------------------------------------------------------------------
if(SIXM_USE_SYSTEM_DEPS)
    find_package(V8 REQUIRED)
    set(V8_LIBRARIES ${V8_LIBRARIES})
    set(V8_INCLUDE_DIRS ${V8_INCLUDE_DIRS})
else()
    # V8 is heavy - use QuickJS as primary, V8 as optional
    FetchContent_Declare(
        quickjs
        GIT_REPOSITORY https://github.com/bellard/quickjs.git
        GIT_TAG        2024-01-13
    )
    FetchContent_MakeAvailable(quickjs)
    add_library(quickjs STATIC ${quickjs_SOURCE_DIR}/quickjs.c ${quickjs_SOURCE_DIR}/libunicode.c ${quickjs_SOURCE_DIR}/libregexp.c ${quickjs_SOURCE_DIR}/libbf.c ${quickjs_SOURCE_DIR}/cutils.c)
    target_include_directories(quickjs PUBLIC ${quickjs_SOURCE_DIR})
    target_compile_definitions(quickjs PUBLIC CONFIG_VERSION=\"2024-01-13\")
    set(QUICKJS_LIBRARIES quickjs)
    set(QUICKJS_INCLUDE_DIRS ${quickjs_SOURCE_DIR})
endif()

# -----------------------------------------------------------------------------
# OpenSSL (Networking/Crypto)
# -----------------------------------------------------------------------------
if(SIXM_USE_SYSTEM_DEPS)
    find_package(OpenSSL REQUIRED)
    set(OPENSSL_LIBRARIES OpenSSL::SSL OpenSSL::Crypto)
else()
    FetchContent_Declare(
        openssl
        GIT_REPOSITORY https://github.com/openssl/openssl.git
        GIT_TAG        openssl-3.2.1
    )
    FetchContent_MakeAvailable(openssl)
    # OpenSSL uses its own build system - we'll link prebuilt or use system
    set(OPENSSL_LIBRARIES OpenSSL::SSL OpenSSL::Crypto)
endif()

# -----------------------------------------------------------------------------
# zlib (Compression)
# -----------------------------------------------------------------------------
if(SIXM_USE_SYSTEM_DEPS)
    find_package(ZLIB REQUIRED)
    set(ZLIB_LIBRARIES ZLIB::ZLIB)
else()
    FetchContent_Declare(
        zlib
        GIT_REPOSITORY https://github.com/madler/zlib.git
        GIT_TAG        v1.3.1
    )
    FetchContent_MakeAvailable(zlib)
    add_library(zlib_static STATIC ${zlib_SOURCE_DIR}/*.c)
    target_include_directories(zlib_static PUBLIC ${zlib_SOURCE_DIR})
    set(ZLIB_LIBRARIES zlib_static)
endif()

# -----------------------------------------------------------------------------
# rapidjson (JSON parsing)
# -----------------------------------------------------------------------------
FetchContent_Declare(
    rapidjson
    GIT_REPOSITORY https://github.com/Tencent/rapidjson.git
    GIT_TAG        v1.1.0
)
FetchContent_MakeAvailable(rapidjson)
add_library(rapidjson INTERFACE)
target_include_directories(rapidjson INTERFACE ${rapidjson_SOURCE_DIR}/include)

# -----------------------------------------------------------------------------
# spdlog (Logging)
# -----------------------------------------------------------------------------
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.13.0
)
FetchContent_MakeAvailable(spdlog)
# Header-only, but we add as target for consistency
add_library(spdlog INTERFACE)
target_include_directories(spdlog INTERFACE ${spdlog_SOURCE_DIR}/include)
target_compile_definitions(spdlog INTERFACE SPDLOG_COMPILED_LIB=0 SPDLOG_FMT_EXTERNAL=1)

# -----------------------------------------------------------------------------
# ENet (Reliable UDP Networking)
# -----------------------------------------------------------------------------
if(SIXM_USE_SYSTEM_DEPS)
    find_package(ENet REQUIRED)
    set(ENET_LIBRARIES ENet::ENet)
else()
    FetchContent_Declare(
        enet
        GIT_REPOSITORY https://github.com/lsalzman/enet.git
        GIT_TAG        1.3.17
    )
    FetchContent_MakeAvailable(enet)
    add_library(enet STATIC ${enet_SOURCE_DIR}/src/*.c)
    target_include_directories(enet PUBLIC ${enet_SOURCE_DIR}/include)
    set(ENET_LIBRARIES enet)
endif()

# -----------------------------------------------------------------------------
# Protobuf (Serialization)
# -----------------------------------------------------------------------------
if(SIXM_USE_SYSTEM_DEPS)
    find_package(Protobuf REQUIRED)
    set(PROTOBUF_LIBRARIES protobuf::libprotobuf)
    set(PROTOC_EXECUTABLE protobuf::protoc)
else()
    FetchContent_Declare(
        protobuf
        GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
        GIT_TAG        v27.3
    )
    FetchContent_MakeAvailable(protobuf)
    # protobuf builds its own targets
    set(PROTOBUF_LIBRARIES protobuf::libprotobuf)
    set(PROTOC_EXECUTABLE protobuf::protoc)
endif()

# -----------------------------------------------------------------------------
# fmt (Formatting - for spdlog)
# -----------------------------------------------------------------------------
FetchContent_Declare(
    fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG        10.2.1
)
FetchContent_MakeAvailable(fmt)

# -----------------------------------------------------------------------------
# gtest (Testing)
# -----------------------------------------------------------------------------
if(SIXM_BUILD_TESTS)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
    )
    FetchContent_MakeAvailable(googletest)
endif()

# -----------------------------------------------------------------------------
# Common Dependency Variables
# -----------------------------------------------------------------------------
set(SIXM_COMMON_DEPS
    ${LUA_LIBRARIES}
    ${QUICKJS_LIBRARIES}
    ${OPENSSL_LIBRARIES}
    ${ZLIB_LIBRARIES}
    rapidjson
    spdlog
    ${ENET_LIBRARIES}
    ${PROTOBUF_LIBRARIES}
    fmt::fmt
)