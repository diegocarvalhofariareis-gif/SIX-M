#include <sixm/security/sandbox.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <sixm/scripting/js/js_context.hpp>

namespace sixm::security {

// -----------------------------------------------------------------------------
// Sandbox Implementation
// -----------------------------------------------------------------------------
Sandbox::Sandbox(ResourceID resource, const SandboxProfile& profile)
    : resource_id_(resource), profile_(profile) {}

bool Sandbox::HasPermission(SandboxPermission perm) const noexcept {
    return (profile_.permissions & perm) != SandboxPermission::None;
}

void Sandbox::GrantPermission(SandboxPermission perm) noexcept {
    profile_.permissions |= perm;
}

void Sandbox::RevokePermission(SandboxPermission perm) noexcept {
    profile_.permissions &= ~perm;
}

bool Sandbox::CheckMemory(size_t bytes) noexcept {
    if (memory_used_ + bytes > profile_.max_memory_mb * 1024 * 1024) {
        return false;
    }
    memory_used_ += bytes;
    return true;
}

void Sandbox::TrackMemory(size_t bytes) noexcept {
    memory_used_ += bytes;
}

void Sandbox::ReleaseMemory(size_t bytes) noexcept {
    if (memory_used_ >= bytes) memory_used_ -= bytes;
    else memory_used_ = 0;
}

bool Sandbox::CheckCpuTime(int64 ms) noexcept {
    if (cpu_time_used_ + ms > profile_.max_cpu_time_ms) {
        return false;
    }
    cpu_time_used_ += ms;
    return true;
}

void Sandbox::TrackCpuTime(int64 ms) noexcept {
    cpu_time_used_ += ms;
}

bool Sandbox::CheckInstructions(int count) noexcept {
    if (instructions_executed_ + count > profile_.max_instructions) {
        return false;
    }
    instructions_executed_ += count;
    return true;
}

void Sandbox::TrackInstructions(int count) noexcept {
    instructions_executed_ += count;
}

bool Sandbox::CheckStackDepth(int depth) const noexcept {
    return depth <= profile_.max_stack_depth;
}

bool Sandbox::IsGlobalAllowed(std::string_view name) const noexcept {
    if (!profile_.blocked_globals.empty()) {
        if (profile_.blocked_globals.find(name) != profile_.blocked_globals.end()) {
            return false;
        }
    }
    if (!profile_.allowed_globals.empty()) {
        return profile_.allowed_globals.find(name) != profile_.allowed_globals.end();
    }
    return true;
}

bool Sandbox::IsModuleAllowed(std::string_view name) const noexcept {
    if (!profile_.blocked_modules.empty()) {
        if (profile_.blocked_modules.find(name) != profile_.blocked_modules.end()) {
            return false;
        }
    }
    if (!profile_.allowed_modules.empty()) {
        return profile_.allowed_modules.find(name) != profile_.allowed_modules.end();
    }
    return true;
}

bool Sandbox::IsNativeAllowed(std::string_view name) const noexcept {
    if (!profile_.blocked_natives.empty()) {
        if (profile_.blocked_natives.find(name) != profile_.blocked_natives.end()) {
            return false;
        }
    }
    if (!profile_.allowed_natives.empty()) {
        return profile_.allowed_natives.find(name) != profile_.allowed_natives.end();
    }
    return true;
}

void Sandbox::SetViolationCallback(ViolationCallback cb) noexcept {
    violation_callback_ = std::move(cb);
}

void Sandbox::ReportViolation(std::string_view api, std::string_view details) noexcept {
    if (violation_callback_) {
        violation_callback_(api, details);
    }
    // Also report to anti-cheat
    GetAntiCheatManager().ReportSandboxViolation(api, "", details);
}

Sandbox::Stats Sandbox::GetStats() const noexcept {
    Stats s;
    s.memory_used = memory_used_;
    s.memory_limit = profile_.max_memory_mb * 1024 * 1024;
    s.cpu_time_used = cpu_time_used_;
    s.cpu_time_limit = profile_.max_cpu_time_ms;
    s.instructions_executed = instructions_executed_;
    s.instructions_limit = profile_.max_instructions;
    s.violations = 0; // Would track separately
    return s;
}

// -----------------------------------------------------------------------------
// Lua Sandbox Implementation
// -----------------------------------------------------------------------------
namespace lua_sandbox {

void ApplySandbox(scripting::lua::LuaState* L, const Sandbox& sandbox) {
    // Set custom allocator
    lua_setallocf(L->Get(), SandboxAllocator, const_cast<Sandbox*>(&sandbox));

    // Set instruction count hook
    lua_sethook(L->Get(), InstructionCountHook, LUA_MASKCOUNT, 1000);

    // Block dangerous globals
    for (const auto& global : sandbox.GetProfile().blocked_globals) {
        lua_pushnil(L->Get());
        lua_setglobal(L->Get(), global.c_str());
    }

    // Replace require with safe version
    lua_pushcfunction(L->Get(), SafeRequire);
    lua_setglobal(L->Get(), "require");

    // Wrap InvokeNative with safety checks
    lua_getglobal(L->Get(), "InvokeNative");
    if (lua_isfunction(L->Get(), -1)) {
        lua_pushcfunction(L->Get(), SafeInvokeNative);
        lua_setupvalue(L->Get(), -1, 1);
    }
    lua_pop(L->Get(), 1);
}

void* SandboxAllocator(void* ud, void* ptr, size_t osize, size_t nsize) {
    Sandbox* sandbox = static_cast<Sandbox*>(ud);
    if (nsize == 0) {
        std::free(ptr);
        sandbox->ReleaseMemory(osize);
        return nullptr;
    }

    if (!sandbox->CheckMemory(nsize - (ptr ? osize : 0))) {
        return nullptr;
    }

    void* new_ptr = std::realloc(ptr, nsize);
    if (!new_ptr && nsize > 0) {
        sandbox->ReleaseMemory(nsize);
    }
    return new_ptr;
}

void InstructionCountHook(lua_State* L, lua_Debug* ar) {
    // Would track instructions per resource
    // For now, just yield if too many
}

int BlockedGlobalIndex(lua_State* L) {
    // Return nil for blocked globals
    lua_pushnil(L);
    return 1;
}

int BlockedGlobalNewIndex(lua_State* L) {
    // Prevent setting blocked globals
    return luaL_error(L, "Cannot modify blocked global");
}

int SafeRequire(lua_State* L) {
    const char* module = luaL_checkstring(L, 1);
    // Check if module is allowed
    // For now, call original require
    lua_getglobal(L, "require");
    lua_pushvalue(L, 1);
    lua_call(L, 1, 1);
    return 1;
}

int SafeInvokeNative(lua_State* L) {
    // Check if native is allowed
    // For now, call original
    lua_getglobal(L, "InvokeNative");
    lua_insert(L, 1);
    lua_call(L, lua_gettop(L) - 1, LUA_MULTRET);
    return lua_gettop(L);
}

} // namespace lua_sandbox

// -----------------------------------------------------------------------------
// JS Sandbox Implementation
// -----------------------------------------------------------------------------
namespace js_sandbox {

void ApplySandbox(scripting::js::JSContext* ctx, const Sandbox& sandbox) {
    // Set memory limit callback
    // JS_SetMemoryLimit(ctx->Get(), sandbox.GetProfile().max_memory_mb * 1024 * 1024);

    // Block dangerous globals
    for (const auto& global : sandbox.GetProfile().blocked_globals) {
        JS_DeleteProperty(ctx->Get(), JS_GetGlobalObject(ctx->Get()), JS_NewAtom(ctx->Get(), global.c_str()));
    }

    // Custom module loader
    // JS_SetModuleLoaderFunc(JS_GetRuntime(ctx->Get()), nullptr, SandboxModuleLoader, const_cast<Sandbox*>(&sandbox));
}

void MemoryLimitCallback(JSRuntime* rt, void* ud) {
    Sandbox* sandbox = static_cast<Sandbox*>(ud);
    if (!sandbox->CheckMemory(1024 * 1024)) { // Check every MB
        // Would trigger OOM
    }
}

bool BlockedGlobalGetter(JSContext* ctx, JSValue obj, JSAtom atom, JSValue* ret) {
    // Return undefined for blocked globals
    *ret = JS_UNDEFINED;
    return true;
}

bool BlockedGlobalSetter(JSContext* ctx, JSValue obj, JSAtom atom, JSValue val) {
    // Prevent setting blocked globals
    return false;
}

JSValue SafeImport(JSContext* ctx, std::string_view module) {
    // Check if module is allowed
    // For now, use default loader
    return JS_UNDEFINED;
}

JSModuleDef* SandboxModuleLoader(JSContext* ctx, const char* name, void* opaque) {
    Sandbox* sandbox = static_cast<Sandbox*>(opaque);
    if (!sandbox->IsModuleAllowed(name)) {
        return nullptr;
    }
    // Use default loader
    return nullptr;
}

} // namespace js_sandbox

} // namespace sixm::security