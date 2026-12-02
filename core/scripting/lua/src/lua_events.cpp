#include <sixm/scripting/lua/lua_events.hpp>
#include <sixm/scripting/lua/lua_runtime.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// EventSystem Implementation
// -----------------------------------------------------------------------------
EventSystem::EventSystem(LuaRuntime* runtime) : runtime_(runtime) {}

int EventSystem::AddHandler(std::string_view event_name, ResourceID resource_id,
                            int handler_ref, bool once) {
    std::lock_guard lock(mutex_);
    auto& entry = events_[std::string(event_name)];
    EventHandler handler;
    handler.resource_id = resource_id;
    handler.handler_ref = handler_ref;
    handler.once = once;
    entry.handlers.push_back(handler);
    return static_cast<int>(entry.handlers.size());
}

int EventSystem::AddNativeHandler(std::string_view event_name, EventCallback callback) {
    std::lock_guard lock(mutex_);
    auto& entry = events_[std::string(event_name)];
    entry.native_handlers.push_back(std::move(callback));
    return static_cast<int>(entry.native_handlers.size());
}

void EventSystem::RemoveHandler(std::string_view event_name, int handler_id) noexcept {
    std::lock_guard lock(mutex_);
    auto it = events_.find(event_name);
    if (it != events_.end()) {
        auto& handlers = it->second.handlers;
        if (handler_id > 0 && handler_id <= static_cast<int>(handlers.size())) {
            handlers.erase(handlers.begin() + handler_id - 1);
        }
    }
}

void EventSystem::RemoveResourceHandlers(ResourceID resource_id) noexcept {
    std::lock_guard lock(mutex_);
    for (auto& [name, entry] : events_) {
        entry.handlers.erase(
            std::remove_if(entry.handlers.begin(), entry.handlers.end(),
                [resource_id](const EventHandler& h) { return h.resource_id == resource_id; }),
            entry.handlers.end());
    }
}

void EventSystem::Trigger(std::string_view event_name, const std::vector<LuaValue>& args) noexcept {
    std::shared_lock lock(mutex_);
    auto it = events_.find(event_name);
    if (it == events_.end()) return;

    // Copy handlers to avoid holding lock during execution
    std::vector<EventHandler> handlers = it->second.handlers;
    std::vector<EventCallback> native_handlers = it->second.native_handlers;
    lock.unlock();

    // Call Lua handlers
    for (auto& handler : handlers) {
        if (auto* state = runtime_->GetState(handler.resource_id)) {
            state->RawGetI(LUA_REGISTRYINDEX, handler.handler_ref);
            if (lua_isfunction(state->Get(), -1)) {
                for (const auto& arg : args) {
                    arg.Push();
                }
                int result = state->PCall(static_cast<int>(args.size()), 0, 0);
                if (result != LUA_OK) {
                    const char* err = lua_tostring(state->Get(), -1);
                    LogManager::Instance().Log(LogCategory::Scripting, LogLevel::Error,
                        "[Event] Error in handler for " + std::string(event_name) + ": " + (err ? err : "unknown"));
                    state->PopError();
                }
            } else {
                state->PopError();
            }
        }
    }

    // Call native handlers
    for (auto& cb : native_handlers) {
        try {
            // Need a temporary state for native callbacks
            // This is simplified - in production use a dedicated state
        } catch (...) {
            LogManager::Instance().Log(LogCategory::Scripting, LogLevel::Error,
                "[Event] Exception in native handler for " + std::string(event_name));
        }
    }
}

void EventSystem::TriggerForResource(std::string_view event_name, ResourceID target_resource,
                                      const std::vector<LuaValue>& args) noexcept {
    std::shared_lock lock(mutex_);
    auto it = events_.find(event_name);
    if (it == events_.end()) return;

    for (auto& handler : it->second.handlers) {
        if (handler.resource_id == target_resource) {
            if (auto* state = runtime_->GetState(handler.resource_id)) {
                state->RawGetI(LUA_REGISTRYINDEX, handler.handler_ref);
                if (lua_isfunction(state->Get(), -1)) {
                    for (const auto& arg : args) {
                        arg.Push();
                    }
                    state->PCall(static_cast<int>(args.size()), 0, 0);
                }
            }
        }
    }
}

void EventSystem::TriggerServer(std::string_view event_name, const std::vector<LuaValue>& args) noexcept {
    // Forward to server via networking layer
    // Implementation depends on NetworkManager
}

bool EventSystem::HasHandlers(std::string_view event_name) const noexcept {
    std::shared_lock lock(mutex_);
    auto it = events_.find(event_name);
    return it != events_.end() && (!it->second.handlers.empty() || !it->second.native_handlers.empty());
}

size_t EventSystem::GetHandlerCount(std::string_view event_name) const noexcept {
    std::shared_lock lock(mutex_);
    auto it = events_.find(event_name);
    if (it == events_.end()) return 0;
    return it->second.handlers.size() + it->second.native_handlers.size();
}

// -----------------------------------------------------------------------------
// NetEventRegistry Implementation
// -----------------------------------------------------------------------------
NetEventRegistry& NetEventRegistry::Instance() noexcept {
    static NetEventRegistry instance;
    return instance;
}

void NetEventRegistry::Register(std::string_view event_name) noexcept {
    std::lock_guard lock(mutex_);
    registered_events_.insert(std::string(event_name));
}

void NetEventRegistry::Unregister(std::string_view event_name) noexcept {
    std::lock_guard lock(mutex_);
    registered_events_.erase(std::string(event_name));
}

bool NetEventRegistry::IsRegistered(std::string_view event_name) const noexcept {
    std::shared_lock lock(mutex_);
    return registered_events_.find(event_name) != registered_events_.end();
}

void NetEventRegistry::OnClientTriggerServerEvent(std::string_view event_name,
                                                   PlayerHandle source,
                                                   const std::vector<LuaValue>& args) noexcept {
    if (!IsRegistered(event_name)) return;
    // Forward to server event system
}

// -----------------------------------------------------------------------------
// Lua API Implementation
// -----------------------------------------------------------------------------
namespace lua_api {

int AddEventHandler(lua_State* L) {
    const char* event_name = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);

    // Get current resource
    LuaState* state = GetStateFromLua(L);
    if (!state) return luaL_error(L, "No resource context");

    int handler_ref = luaL_ref(L, LUA_REGISTRYINDEX);
    int handler_id = GetEventSystem()->AddHandler(event_name, state->GetResourceId(), handler_ref);

    lua_pushinteger(L, handler_id);
    return 1;
}

int RemoveEventHandler(lua_State* L) {
    int handler_id = luaL_checkinteger(L, 1);
    // Would need to track which event this handler belongs to
    lua_pushboolean(L, 1);
    return 1;
}

int TriggerEvent(lua_State* L) {
    const char* event_name = luaL_checkstring(L, 1);
    int nargs = lua_gettop(L) - 1;

    std::vector<LuaValue> args;
    args.reserve(nargs);
    for (int i = 2; i <= nargs + 1; ++i) {
        args.emplace_back(GetStateFromLua(L), i);
    }

    GetEventSystem()->Trigger(event_name, args);
    return 0;
}

int TriggerServerEvent(lua_State* L) {
    const char* event_name = luaL_checkstring(L, 1);
    int nargs = lua_gettop(L) - 1;

    std::vector<LuaValue> args;
    args.reserve(nargs);
    for (int i = 2; i <= nargs + 1; ++i) {
        args.emplace_back(GetStateFromLua(L), i);
    }

    GetEventSystem()->TriggerServer(event_name, args);
    return 0;
}

int RegisterNetEvent(lua_State* L) {
    const char* event_name = luaL_checkstring(L, 1);
    NetEventRegistry::Instance().Register(event_name);
    return 0;
}

int WasEventCanceled(lua_State* L) {
    lua_pushboolean(L, 0);
    return 1;
}

int CancelEvent(lua_State* L) {
    // Set event canceled flag
    return 0;
}

// Helper to get event system from global runtime
EventSystem* GetEventSystem() {
    return &GetGlobalRuntime().GetEventSystem();
}

LuaState* GetStateFromLua(lua_State* L) {
    // In production, store state pointer in registry
    return nullptr;
}

} // namespace lua_api

} // namespace sixm::scripting::lua