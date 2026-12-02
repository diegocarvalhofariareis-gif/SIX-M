#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <functional>
#include <vector>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Export System (Client/Server Export Calls)
// Mirrors FiveM's exports['resource'].function() pattern
// -----------------------------------------------------------------------------

struct ExportEntry {
    std::string name;
    ResourceID resource_id;
    int handler_ref; // Lua registry reference
    bool is_server = false;
    std::string description;
};

class SIXM_SHARED_API ExportRegistry {
    std::unordered_map<std::string, std::vector<ExportEntry>> exports_; // resource -> exports
    std::mutex mutex_;

public:
    static ExportRegistry& Instance() noexcept;

    // Register an export
    void Register(ResourceID resource_id, std::string_view name, int handler_ref,
                  bool is_server = false, std::string_view desc = "");

    // Unregister
    void Unregister(ResourceID resource_id, std::string_view name, bool is_server = false);
    void UnregisterAll(ResourceID resource_id) noexcept;

    // Find export
    [[nodiscard]] const ExportEntry* Find(std::string_view resource, std::string_view name,
                                           bool is_server = false) const noexcept;

    // Get all exports for a resource
    [[nodiscard]] std::vector<ExportEntry> GetExports(ResourceID resource_id,
                                                       bool is_server = false) const noexcept;

    // Call export
    [[nodiscard]] Result<std::vector<LuaValue>> Call(std::string_view resource,
                                                      std::string_view name,
                                                      std::vector<LuaValue> args,
                                                      bool is_server = false) noexcept;

    // Iterate all
    template<typename F>
    void ForEach(F&& f) const {
        for (auto& [res, entries] : exports_) {
            for (auto& entry : entries) {
                f(entry);
            }
        }
    }
};

// -----------------------------------------------------------------------------
// Export Proxy (Lua-side: exports['resource'].function())
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ExportProxy {
    std::string resource_name_;
    bool is_server_ = false;

public:
    ExportProxy(std::string_view resource, bool is_server = false)
        : resource_name_(resource), is_server_(is_server) {}

    // Index metamethod: exports['resource'].functionName
    [[nodiscard]] LuaValue GetFunction(std::string_view name) noexcept;

    // Call metamethod: exports['resource']('functionName', args...)
    [[nodiscard]] Result<std::vector<LuaValue>> Call(std::string_view function,
                                                      std::vector<LuaValue> args) noexcept;
};

// -----------------------------------------------------------------------------
// Global Exports Table (exports)
// -----------------------------------------------------------------------------
namespace lua_api {

// exports['resourceName'] -> proxy table
int ExportsIndex(lua_State* L);
int ExportsNewIndex(lua_State* L);
int ExportsCall(lua_State* L);
int ExportsPairs(lua_State* L);

void RegisterExportsTable(LuaState* L) noexcept;

} // namespace lua_api

// -----------------------------------------------------------------------------
// Server Export Calls (Client -> Server RPC)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ServerExportManager {
    struct PendingCall {
        uint64 call_id;
        std::string resource;
        std::string export_name;
        std::vector<LuaValue> args;
        std::shared_ptr<PromiseState> promise;
        int64 timeout_ms;
        int64 start_time;
    };

    std::unordered_map<uint64, PendingCall> pending_calls_;
    std::mutex mutex_;
    uint64 next_call_id_ = 1;

public:
    // Call server export from client
    [[nodiscard]] LuaPromise CallServerExport(std::string_view resource,
                                               std::string_view export_name,
                                               std::vector<LuaValue> args,
                                               int64 timeout_ms = 5000);

    // Handle response from server
    void HandleResponse(uint64 call_id, std::vector<LuaValue> result, std::string_view error = "") noexcept;

    // Tick (check timeouts)
    void Tick(int64 current_time_ms) noexcept;
};

// -----------------------------------------------------------------------------
// Client Export Calls (Server -> Client RPC)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ClientExportManager {
    // Similar to ServerExportManager but for server calling client exports
public:
    // Call client export from server (to specific player or all)
    [[nodiscard]] LuaPromise CallClientExport(PlayerHandle target,
                                               std::string_view resource,
                                               std::string_view export_name,
                                               std::vector<LuaValue> args,
                                               int64 timeout_ms = 5000);

    // Broadcast to all clients
    [[nodiscard]] LuaPromise BroadcastClientExport(std::string_view resource,
                                                    std::string_view export_name,
                                                    std::vector<LuaValue> args,
                                                    int64 timeout_ms = 5000);
};

} // namespace sixm::scripting::lua