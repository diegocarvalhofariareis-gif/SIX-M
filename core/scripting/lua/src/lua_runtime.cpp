#include <sixm/scripting/lua/lua_runtime.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <sixm/scripting/lua/lua_natives.hpp>
#include <sixm/scripting/lua/lua_events.hpp>
#include <sixm/scripting/lua/lua_promise.hpp>
#include <sixm/scripting/lua/lua_resource.hpp>
#include <sixm/scripting/lua/lua_exports.hpp>
#include <sixm/scripting/lua/lua_debug.hpp>
#include <sixm/scripting/lua/six.lua.hpp>
#include <lua.hpp>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// LuaRuntime Implementation
// -----------------------------------------------------------------------------
LuaRuntime::LuaRuntime(const Config& config) : config_(config) {
    // Initialize built-in natives
    InitializeBuiltinNatives();
}

LuaRuntime::~LuaRuntime() {
    std::lock_guard lock(mutex_);
    states_.clear();
}

Result<LuaState*> LuaRuntime::CreateState(ResourceID resource_id, std::string_view resource_name) {
    std::lock_guard lock(mutex_);

    if (states_.find(resource_id) != states_.end()) {
        return ErrorCode::AlreadyExists;
    }

    auto state = std::make_unique<LuaState>(resource_id, resource_name, config_.max_memory_mb * 1024 * 1024);
    LuaState* raw = state.get();

    // Load standard library
    state->OpenLibs();

    // Load six.lua
    int result = state->LoadBuffer(SIX_LUA_SOURCE, "=six.lua");
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }
    result = state->PCall(0, 0, 0);
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    // Register debug hook if enabled
    if (config_.enable_debug) {
        state->SetHook([](lua_State* L, lua_Debug* ar) {
            DebugManager::HookCallback(L, ar);
        }, LUA_MASKLINE | LUA_MASKCALL | LUA_MASKRET, 0);
    }

    // Disable dangerous libraries
    for (const auto& lib : config_.disabled_libs) {
        lua_pushnil(state->Get());
        lua_setglobal(state->Get(), lib.c_str());
    }

    states_[resource_id] = std::move(state);
    return raw;
}

LuaState* LuaRuntime::GetState(ResourceID resource_id) noexcept {
    std::lock_guard lock(mutex_);
    auto it = states_.find(resource_id);
    return it != states_.end() ? it->second.get() : nullptr;
}

const LuaState* LuaRuntime::GetState(ResourceID resource_id) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = states_.find(resource_id);
    return it != states_.end() ? it->second.get() : nullptr;
}

void LuaRuntime::RemoveState(ResourceID resource_id) noexcept {
    std::lock_guard lock(mutex_);
    states_.erase(resource_id);
}

Result<std::vector<LuaValue>> LuaRuntime::Execute(ResourceID resource_id, std::string_view code, std::string_view chunk_name) {
    LuaState* state = GetState(resource_id);
    if (!state) return ErrorCode::NotFound;

    int result = state->LoadBuffer(code, chunk_name);
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    result = state->PCall(0, LUA_MULTRET, 0);
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    // Collect return values
    std::vector<LuaValue> results;
    int nresults = state->GetTop();
    for (int i = 1; i <= nresults; ++i) {
        results.emplace_back(state, i);
    }
    state->SetTop(0);

    return results;
}

Result<void> LuaRuntime::LoadFile(ResourceID resource_id, std::filesystem::path path) {
    LuaState* state = GetState(resource_id);
    if (!state) return ErrorCode::NotFound;

    int result = state->LoadFile(path.string());
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    result = state->PCall(0, 0, 0);
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    return Success();
}

void LuaRuntime::CollectGarbage() noexcept {
    std::lock_guard lock(mutex_);
    for (auto& [id, state] : states_) {
        state->GC(LUA_GCCOLLECT);
    }
}

size_t LuaRuntime::GetMemoryUsage(ResourceID resource_id) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = states_.find(resource_id);
    return it != states_.end() ? it->second->GetMemoryUsage() : 0;
}

void LuaRuntime::SetDebugHook(DebugHook hook) noexcept {
    debug_hook_ = std::move(hook);
}

LuaRuntime& GetGlobalRuntime() noexcept {
    static LuaRuntime instance;
    return instance;
}

} // namespace sixm::scripting::lua