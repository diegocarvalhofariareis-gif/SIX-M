#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_set>
#include <functional>
#include <mutex>

namespace sixm::security {

// -----------------------------------------------------------------------------
// Script Sandbox (Lua/JS)
// Restricts dangerous APIs, limits resources, isolates resources
// -----------------------------------------------------------------------------

enum class SandboxPermission : uint32 {
    None            = 0,
    // File System
    FileRead        = 1 << 0,
    FileWrite       = 1 << 1,
    FileDelete      = 1 << 2,
    FileList        = 1 << 3,
    // Network
    NetworkConnect  = 1 << 4,
    NetworkListen   = 1 << 5,
    NetworkHttp     = 1 << 6,
    // System
    ProcessSpawn    = 1 << 7,
    ProcessKill     = 1 << 8,
    EnvRead         = 1 << 9,
    EnvWrite        = 1 << 10,
    // Debug/Introspection
    DebugAccess     = 1 << 11,
    LoadLibrary     = 1 << 12,
    NativeCall      = 1 << 13,
    // Resources
    ResourceStart   = 1 << 14,
    ResourceStop    = 1 << 15,
    ResourceRestart = 1 << 16,
    // Game
    EntityCreate    = 1 << 17,
    EntityDelete    = 1 << 18,
    PlayerModify    = 1 << 19,
    WorldModify     = 1 << 20,
    // Admin
    AdminCommands   = 1 << 30,
    Unrestricted    = 1 << 31,
};

SIXM_DECLARE_FLAGS(SandboxPermission)

struct SandboxProfile {
    std::string name;
    SandboxPermission permissions = SandboxPermission::None;
    size_t max_memory_mb = 64;
    int64 max_cpu_time_ms = 5000; // per tick
    int max_instructions = 1000000; // Lua/JS instruction limit
    int max_stack_depth = 1000;
    std::unordered_set<std::string> allowed_globals; // Lua globals / JS builtins
    std::unordered_set<std::string> blocked_globals;
    std::unordered_set<std::string> allowed_modules; // require() / import()
    std::unordered_set<std::string> blocked_modules;
    std::unordered_set<std::string> allowed_natives; // Game natives
    std::unordered_set<std::string> blocked_natives;
};

class SIXM_SHARED_API Sandbox {
    SandboxProfile profile_;
    ResourceID resource_id_;
    std::atomic<size_t> memory_used_ = 0;
    std::atomic<int64> cpu_time_used_ = 0;
    std::atomic<int> instructions_executed_ = 0;
    std::mutex mutex_;

public:
    explicit Sandbox(ResourceID resource, const SandboxProfile& profile = {});
    ~Sandbox() = default;

    // -------------------------------------------------------------------------
    // Permission Checks
    // -------------------------------------------------------------------------
    [[nodiscard]] bool HasPermission(SandboxPermission perm) const noexcept;
    void GrantPermission(SandboxPermission perm) noexcept;
    void RevokePermission(SandboxPermission perm) noexcept;

    // -------------------------------------------------------------------------
    // Resource Limits
    // -------------------------------------------------------------------------
    [[nodiscard]] bool CheckMemory(size_t bytes) noexcept;
    void TrackMemory(size_t bytes) noexcept;
    void ReleaseMemory(size_t bytes) noexcept;

    [[nodiscard]] bool CheckCpuTime(int64 ms) noexcept;
    void TrackCpuTime(int64 ms) noexcept;

    [[nodiscard]] bool CheckInstructions(int count) noexcept;
    void TrackInstructions(int count) noexcept;

    [[nodiscard]] bool CheckStackDepth(int depth) const noexcept;

    // -------------------------------------------------------------------------
    // Global/Module Access Control
    // -------------------------------------------------------------------------
    [[nodiscard]] bool IsGlobalAllowed(std::string_view name) const noexcept;
    [[nodiscard]] bool IsModuleAllowed(std::string_view name) const noexcept;
    [[nodiscard]] bool IsNativeAllowed(std::string_view name) const noexcept;

    // -------------------------------------------------------------------------
    // Violation Reporting
    // -------------------------------------------------------------------------
    using ViolationCallback = std::function<void(std::string_view api, std::string_view details)>;
    void SetViolationCallback(ViolationCallback cb) noexcept;

    void ReportViolation(std::string_view api, std::string_view details) noexcept;

    // -------------------------------------------------------------------------
    // Profile Access
    // -------------------------------------------------------------------------
    [[nodiscard]] const SandboxProfile& GetProfile() const noexcept { return profile_; }
    [[nodiscard]] SandboxProfile& GetProfile() noexcept { return profile_; }
    [[nodiscard]] ResourceID GetResourceId() const noexcept { return resource_id_; }

    // -------------------------------------------------------------------------
    // Stats
    // -------------------------------------------------------------------------
    struct Stats {
        size_t memory_used = 0;
        size_t memory_limit = 0;
        int64 cpu_time_used = 0;
        int64 cpu_time_limit = 0;
        int instructions_executed = 0;
        int instructions_limit = 0;
        int violations = 0;
    };
    [[nodiscard]] Stats GetStats() const noexcept;
};

// -----------------------------------------------------------------------------
// Predefined Profiles
// -----------------------------------------------------------------------------
namespace sandbox_profiles {

// Default client-side resource (untrusted)
inline SandboxProfile ClientResource() {
    SandboxProfile p;
    p.name = "client_resource";
    p.permissions = SandboxPermission::FileRead | SandboxPermission::NetworkHttp;
    p.max_memory_mb = 32;
    p.max_cpu_time_ms = 100;
    p.max_instructions = 500000;
    p.allowed_globals = {"math", "string", "table", "vector3", "vector4", "Citizen", "json", "Promise"};
    p.blocked_globals = {"io", "os", "debug", "package", "load", "loadfile", "dofile", "require"};
    p.allowed_modules = {"sixm", "sixm/ui", "sixm/utils"};
    p.blocked_modules = {"ffi", "socket", "ssl", "lfs"};
    p.allowed_natives = {}; // All by default, blocklist used
    p.blocked_natives = {"SET_ENTITY_INVINCIBLE", "SET_PLAYER_INVINCIBLE", "GIVE_WEAPON_TO_PED"};
    return p;
}

// Default server-side resource (semi-trusted)
inline SandboxProfile ServerResource() {
    SandboxProfile p;
    p.name = "server_resource";
    p.permissions = SandboxPermission::FileRead | SandboxPermission::FileWrite |
                    SandboxPermission::NetworkHttp | SandboxPermission::NetworkConnect |
                    SandboxPermission::ProcessSpawn;
    p.max_memory_mb = 128;
    p.max_cpu_time_ms = 500;
    p.max_instructions = 2000000;
    p.allowed_globals = {"math", "string", "table", "vector3", "vector4", "Citizen", "json", "Promise", "MySQL"};
    p.blocked_globals = {"io", "os", "debug"};
    p.allowed_modules = {"sixm", "sixm/db", "sixm/utils", "sixm/http"};
    p.blocked_modules = {"ffi", "socket", "ssl", "lfs"};
    return p;
}

// Trusted system resource (core)
inline SandboxProfile SystemResource() {
    SandboxProfile p;
    p.name = "system_resource";
    p.permissions = SandboxPermission::Unrestricted;
    p.max_memory_mb = 512;
    p.max_cpu_time_ms = 5000;
    p.max_instructions = 10000000;
    p.allowed_globals = {}; // All allowed
    p.blocked_globals = {};
    p.allowed_modules = {}; // All allowed
    p.blocked_modules = {};
    return p;
}

// UI resource (NUI/CEF)
inline SandboxProfile UiResource() {
    SandboxProfile p;
    p.name = "ui_resource";
    p.permissions = SandboxPermission::FileRead | SandboxPermission::NetworkHttp;
    p.max_memory_mb = 64;
    p.max_cpu_time_ms = 200;
    p.max_instructions = 1000000;
    p.allowed_globals = {"math", "string", "table", "json", "Promise"};
    p.blocked_globals = {"io", "os", "debug", "Citizen"};
    p.allowed_modules = {"sixm/ui"};
    p.blocked_modules = {"ffi", "socket", "ssl", "lfs", "sixm/game"};
    return p;
}

} // namespace sandbox_profiles

// -----------------------------------------------------------------------------
// Lua Sandbox Implementation
// -----------------------------------------------------------------------------
namespace lua_sandbox {

// Apply sandbox to Lua state
void ApplySandbox(scripting::lua::LuaState* L, const Sandbox& sandbox) noexcept;

// Custom Lua allocator with memory tracking
void* SandboxAllocator(void* ud, void* ptr, size_t osize, size_t nsize) noexcept;

// Lua debug hook for instruction counting
void InstructionCountHook(lua_State* L, lua_Debug* ar) noexcept;

// Blocked global access
int BlockedGlobalIndex(lua_State* L) noexcept;
int BlockedGlobalNewIndex(lua_State* L) noexcept;

// Safe require()
int SafeRequire(lua_State* L) noexcept;

// Safe native call wrapper
int SafeInvokeNative(lua_State* L) noexcept;

} // namespace lua_sandbox

// -----------------------------------------------------------------------------
// JS Sandbox Implementation
// -----------------------------------------------------------------------------
namespace js_sandbox {

// Apply sandbox to JS context
void ApplySandbox(scripting::js::JSContext* ctx, const Sandbox& sandbox) noexcept;

// JS memory limit callback
void MemoryLimitCallback(JSRuntime* rt, void* ud) noexcept;

// Blocked global property access
bool BlockedGlobalGetter(JSContext* ctx, JSValue obj, JSAtom atom, JSValue* ret) noexcept;
bool BlockedGlobalSetter(JSContext* ctx, JSValue obj, JSAtom atom, JSValue val) noexcept;

// Safe import()
JSValue SafeImport(JSContext* ctx, std::string_view module) noexcept;

// Module loader with sandbox
JSModuleDef* SandboxModuleLoader(JSContext* ctx, const char* name, void* opaque) noexcept;

} // namespace js_sandbox

} // namespace sixm::security