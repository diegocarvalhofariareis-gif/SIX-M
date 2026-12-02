#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <string>
#include <string_view>
#include <functional>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <memory>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Event System (FiveM-style: TriggerEvent, AddEventHandler, etc.)
// -----------------------------------------------------------------------------

struct EventHandler {
    ResourceID resource_id;
    int handler_ref; // Lua registry reference
    bool is_server = false;
    bool once = false;
};

using EventCallback = std::function<void(LuaState*, const std::vector<LuaValue>&)>;

class SIXM_SHARED_API EventSystem {
    struct EventEntry {
        std::vector<EventHandler> handlers;
        std::vector<EventCallback> native_handlers;
    };

    std::unordered_map<std::string, EventEntry> events_;
    mutable std::shared_mutex mutex_;
    LuaRuntime* runtime_ = nullptr;

public:
    explicit EventSystem(LuaRuntime* runtime) : runtime_(runtime) {}

    // Add Lua event handler
    // Returns handler ID for removal
    [[nodiscard]] int AddHandler(std::string_view event_name, ResourceID resource_id,
                                 int handler_ref, bool once = false);

    // Add native C++ handler
    [[nodiscard]] int AddNativeHandler(std::string_view event_name, EventCallback callback);

    // Remove handler
    void RemoveHandler(std::string_view event_name, int handler_id) noexcept;

    // Remove all handlers for a resource
    void RemoveResourceHandlers(ResourceID resource_id) noexcept;

    // Trigger event (client -> client, or server -> client)
    void Trigger(std::string_view event_name, const std::vector<LuaValue>& args) noexcept;

    // Trigger event for specific resource
    void TriggerForResource(std::string_view event_name, ResourceID target_resource,
                            const std::vector<LuaValue>& args) noexcept;

    // Trigger server event (client -> server)
    void TriggerServer(std::string_view event_name, const std::vector<LuaValue>& args) noexcept;

    // Check if event has handlers
    [[nodiscard]] bool HasHandlers(std::string_view event_name) const noexcept;

    // Get handler count
    [[nodiscard]] size_t GetHandlerCount(std::string_view event_name) const noexcept;

    // Built-in events
    static constexpr std::string_view ON_RESOURCE_START = "onResourceStart";
    static constexpr std::string_view ON_RESOURCE_STOP = "onResourceStop";
    static constexpr std::string_view ON_CLIENT_GAME_TYPE_CHANGED = "onClientGameTypeChanged";
    static constexpr std::string_view ON_PLAYER_JOINING = "playerJoining";
    static constexpr std::string_view ON_PLAYER_CONNECTING = "playerConnecting";
    static constexpr std::string_view ON_PLAYER_DROPPED = "playerDropped";
    static constexpr std::string_view ON_CHAT_MESSAGE = "chatMessage";
    static constexpr std::string_view ON_GAME_EVENT = "gameEvent";
};

// -----------------------------------------------------------------------------
// Event Helper Macros (for Lua)
// -----------------------------------------------------------------------------
// In Lua:
// AddEventHandler('eventName', function(args...)
//     -- handler
// end)
//
// TriggerEvent('eventName', args...)
//
// RegisterNetEvent('eventName') -- for server events
// TriggerServerEvent('eventName', args...)

// -----------------------------------------------------------------------------
// Net Event Registration (Client <-> Server)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API NetEventRegistry {
    std::unordered_set<std::string> registered_events_;
    mutable std::shared_mutex mutex_;

public:
    static NetEventRegistry& Instance() noexcept;

    void Register(std::string_view event_name) noexcept;
    void Unregister(std::string_view event_name) noexcept;
    [[nodiscard]] bool IsRegistered(std::string_view event_name) const noexcept;

    // Called when client triggers server event
    void OnClientTriggerServerEvent(std::string_view event_name,
                                    PlayerHandle source,
                                    const std::vector<LuaValue>& args) noexcept;
};

// -----------------------------------------------------------------------------
// Lua API Functions (exposed to scripts)
// -----------------------------------------------------------------------------
namespace lua_api {

int AddEventHandler(lua_State* L);
int RemoveEventHandler(lua_State* L);
int TriggerEvent(lua_State* L);
int TriggerServerEvent(lua_State* L);
int RegisterNetEvent(lua_State* L);
int WasEventCanceled(lua_State* L);
int CancelEvent(lua_State* L);

} // namespace lua_api

} // namespace sixm::scripting::lua