#include <sixm/scripting/lua/lua_exports.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// ExportRegistry Implementation
// -----------------------------------------------------------------------------
ExportRegistry& ExportRegistry::Instance() noexcept {
    static ExportRegistry instance;
    return instance;
}

void ExportRegistry::Register(ResourceID resource_id, std::string_view name, int handler_ref,
                               bool is_server, std::string_view desc) {
    std::lock_guard lock(mutex_);
    ExportEntry entry;
    entry.name = name;
    entry.resource_id = resource_id;
    entry.handler_ref = handler_ref;
    entry.is_server = is_server;
    entry.description = desc;
    exports_[std::string(name)].push_back(entry);
}

void ExportRegistry::Unregister(ResourceID resource_id, std::string_view name, bool is_server) {
    std::lock_guard lock(mutex_);
    auto it = exports_.find(name);
    if (it != exports_.end()) {
        it->second.erase(
            std::remove_if(it->second.begin(), it->second.end(),
                [resource_id, is_server](const ExportEntry& e) {
                    return e.resource_id == resource_id && e.is_server == is_server;
                }),
            it->second.end());
        if (it->second.empty()) exports_.erase(it);
    }
}

void ExportRegistry::UnregisterAll(ResourceID resource_id) noexcept {
    std::lock_guard lock(mutex_);
    for (auto it = exports_.begin(); it != exports_.end();) {
        it->second.erase(
            std::remove_if(it->second.begin(), it->second.end(),
                [resource_id](const ExportEntry& e) { return e.resource_id == resource_id; }),
            it->second.end());
        if (it->second.empty()) it = exports_.erase(it);
        else ++it;
    }
}

const ExportEntry* ExportRegistry::Find(std::string_view resource, std::string_view name,
                                         bool is_server) const noexcept {
    std::shared_lock lock(mutex_);
    auto it = exports_.find(name);
    if (it == exports_.end()) return nullptr;
    for (const auto& entry : it->second) {
        // Would need to check resource name
        if (entry.is_server == is_server) return &entry;
    }
    return nullptr;
}

std::vector<ExportEntry> ExportRegistry::GetExports(ResourceID resource_id, bool is_server) const noexcept {
    std::shared_lock lock(mutex_);
    std::vector<ExportEntry> result;
    for (const auto& [name, entries] : exports_) {
        for (const auto& entry : entries) {
            if (entry.resource_id == resource_id && entry.is_server == is_server) {
                result.push_back(entry);
            }
        }
    }
    return result;
}

Result<std::vector<LuaValue>> ExportRegistry::Call(std::string_view resource,
                                                    std::string_view name,
                                                    std::vector<LuaValue> args,
                                                    bool is_server) {
    const ExportEntry* entry = Find(resource, name, is_server);
    if (!entry) return ErrorCode::NotFound;

    // Get resource's Lua state
    // This would need access to ResourceManager
    return ErrorCode::NotImplemented;
}

// -----------------------------------------------------------------------------
// ExportProxy Implementation
// -----------------------------------------------------------------------------
LuaValue ExportProxy::GetFunction(std::string_view name) {
    // Return a callable that forwards to ExportRegistry::Call
    return LuaValue(); // Placeholder
}

Result<std::vector<LuaValue>> ExportProxy::Call(std::string_view function,
                                                 std::vector<LuaValue> args) {
    return ExportRegistry::Instance().Call(resource_name_, function, args, is_server_);
}

// -----------------------------------------------------------------------------
// Global Exports Table
// -----------------------------------------------------------------------------
namespace lua_api {

int ExportsIndex(lua_State* L) {
    const char* resource_name = luaL_checkstring(L, 2);
    // Create export proxy table
    lua_newtable(L);
    // Set metatable with __index, __call, __pairs
    lua_newtable(L);
    lua_pushcfunction(L, ExportsIndex); lua_setfield(L, -2, "__index");
    lua_pushcfunction(L, ExportsCall); lua_setfield(L, -2, "__call");
    lua_pushcfunction(L, ExportsPairs); lua_setfield(L, -2, "__pairs");
    lua_setmetatable(L, -2);
    return 1;
}

int ExportsNewIndex(lua_State* L) {
    // Prevent setting exports
    return luaL_error(L, "Cannot set exports directly");
}

int ExportsCall(lua_State* L) {
    // exports['resource']('function', args...)
    const char* func_name = luaL_checkstring(L, 2);
    int nargs = lua_gettop(L) - 2;
    // Call export
    return 0;
}

int ExportsPairs(lua_State* L) {
    // Return iterator for exports
    lua_pushcfunction(L, [](lua_State* L) -> int { return 0; });
    lua_pushvalue(L, 1);
    lua_pushnil(L);
    return 3;
}

void RegisterExportsTable(LuaState* L) noexcept {
    lua_newtable(L);
    lua_newtable(L);
    lua_pushcfunction(L, ExportsIndex); lua_setfield(L, -2, "__index");
    lua_pushcfunction(L, ExportsNewIndex); lua_setfield(L, -2, "__newindex");
    lua_pushcfunction(L, ExportsCall); lua_setfield(L, -2, "__call");
    lua_pushcfunction(L, ExportsPairs); lua_setfield(L, -2, "__pairs");
    lua_setmetatable(L, -2);
    lua_setglobal(L->Get(), "exports");

    // server_exports
    lua_newtable(L);
    lua_newtable(L);
    lua_pushcfunction(L, ExportsIndex); lua_setfield(L, -2, "__index");
    lua_pushcfunction(L, ExportsNewIndex); lua_setfield(L, -2, "__newindex");
    lua_pushcfunction(L, ExportsCall); lua_setfield(L, -2, "__call");
    lua_pushcfunction(L, ExportsPairs); lua_setfield(L, -2, "__pairs");
    lua_setmetatable(L, -2);
    lua_setglobal(L->Get(), "server_exports");
}

} // namespace lua_api

// -----------------------------------------------------------------------------
// ServerExportManager Implementation
// -----------------------------------------------------------------------------
LuaPromise ServerExportManager::CallServerExport(std::string_view resource,
                                                  std::string_view export_name,
                                                  std::vector<LuaValue> args,
                                                  int64 timeout_ms) {
    uint64 call_id = next_call_id_++;
    auto promise = LuaPromise::Create(nullptr); // Would need LuaState

    PendingCall pending;
    pending.call_id = call_id;
    pending.resource = resource;
    pending.export_name = export_name;
    pending.args = std::move(args);
    pending.promise = promise.GetState(); // Would need access to state
    pending.timeout_ms = timeout_ms;
    pending.start_time = sixm::time::SteadyClock::Now();

    {
        std::lock_guard lock(mutex_);
        pending_calls_[call_id] = std::move(pending);
    }

    // Send to server via network
    return promise;
}

void ServerExportManager::HandleResponse(uint64 call_id, std::vector<LuaValue> result, std::string_view error) noexcept {
    std::lock_guard lock(mutex_);
    auto it = pending_calls_.find(call_id);
    if (it != pending_calls_.end()) {
        if (error.empty()) {
            it->second.promise->Resolve(std::move(result));
        } else {
            it->second.promise->Reject(error);
        }
        pending_calls_.erase(it);
    }
}

void ServerExportManager::Tick(int64 current_time_ms) noexcept {
    std::lock_guard lock(mutex_);
    for (auto it = pending_calls_.begin(); it != pending_calls_.end();) {
        if (current_time_ms - it->second.start_time > it->second.timeout_ms) {
            it->second.promise->Reject("Timeout");
            it = pending_calls_.erase(it);
        } else {
            ++it;
        }
    }
}

// -----------------------------------------------------------------------------
// ClientExportManager Implementation
// -----------------------------------------------------------------------------
LuaPromise ClientExportManager::CallClientExport(PlayerHandle target,
                                                  std::string_view resource,
                                                  std::string_view export_name,
                                                  std::vector<LuaValue> args,
                                                  int64 timeout_ms) {
    // Similar to ServerExportManager but for client calls
    return LuaPromise();
}

LuaPromise ClientExportManager::BroadcastClientExport(std::string_view resource,
                                                       std::string_view export_name,
                                                       std::vector<LuaValue> args,
                                                       int64 timeout_ms) {
    return LuaPromise();
}

} // namespace sixm::scripting::lua