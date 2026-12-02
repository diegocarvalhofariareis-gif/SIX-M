#include <sixm/scripting/lua/lua_natives.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <sixm/hash.hpp>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// NativeRegistry Implementation
// -----------------------------------------------------------------------------
NativeRegistry& NativeRegistry::Instance() noexcept {
    static NativeRegistry instance;
    return instance;
}

void NativeRegistry::Register(uint64 hash, std::string_view name, lua_CFunction func,
                               std::string_view desc, bool client, bool server) {
    std::lock_guard lock(mutex_);
    NativeInfo info;
    info.name = name;
    info.hash = std::to_string(hash);
    info.func = func;
    info.description = desc;
    info.is_client = client;
    info.is_server = server;

    natives_by_hash_[hash] = std::move(info);
    hash_by_name_[name] = hash;
}

void NativeRegistry::Register(std::string_view name, lua_CFunction func,
                               std::string_view desc, bool client, bool server) {
    uint64 hash = sixm::RageHash64(name);
    Register(hash, name, func, desc, client, server);
}

const NativeInfo* NativeRegistry::FindByHash(uint64 hash) const noexcept {
    auto it = natives_by_hash_.find(hash);
    return it != natives_by_hash_.end() ? &it->second : nullptr;
}

const NativeInfo* NativeRegistry::FindByName(std::string_view name) const noexcept {
    auto it = hash_by_name_.find(name);
    return it != hash_by_name_.end() ? FindByHash(it->second) : nullptr;
}

uint64 NativeRegistry::GetHash(std::string_view name) const noexcept {
    auto it = hash_by_name_.find(name);
    return it != hash_by_name_.end() ? it->second : sixm::RageHash64(name);
}

int NativeRegistry::InvokeNative(lua_State* L) {
    // Stack: hash, arg1, arg2, ...
    int nargs = lua_gettop(L) - 1;
    if (nargs < 0) return 0;

    uint64 hash = luaL_checkinteger(L, 1);
    auto* reg = &Instance();
    const NativeInfo* info = reg->FindByHash(hash);

    if (!info) {
        lua_pushnil(L);
        return 1;
    }

    // Call the native function
    return info->func(L);
}

// -----------------------------------------------------------------------------
// NativeArgs Implementation
// -----------------------------------------------------------------------------
template<>
bool NativeArgs::Get<bool>(int idx) const noexcept {
    return lua_toboolean(L_, base_ + idx - 1);
}

template<>
int NativeArgs::Get<int>(int idx) const noexcept {
    return static_cast<int>(luaL_checkinteger(L_, base_ + idx - 1));
}

template<>
int64 NativeArgs::Get<int64>(int idx) const noexcept {
    return luaL_checkinteger(L_, base_ + idx - 1);
}

template<>
double NativeArgs::Get<double>(int idx) const noexcept {
    return luaL_checknumber(L_, base_ + idx - 1);
}

template<>
float NativeArgs::Get<float>(int idx) const noexcept {
    return static_cast<float>(luaL_checknumber(L_, base_ + idx - 1));
}

template<>
std::string NativeArgs::Get<std::string>(int idx) const noexcept {
    size_t len;
    const char* s = luaL_checklstring(L_, base_ + idx - 1, &len);
    return std::string(s, len);
}

template<>
std::string_view NativeArgs::Get<std::string_view>(int idx) const noexcept {
    size_t len;
    const char* s = luaL_checklstring(L_, base_ + idx - 1, &len);
    return std::string_view(s, len);
}

template<>
EntityHandle NativeArgs::Get<EntityHandle>(int idx) const noexcept {
    return static_cast<EntityHandle>(luaL_checkinteger(L_, base_ + idx - 1));
}

template<>
Vector3 NativeArgs::Get<Vector3>(int idx) const noexcept {
    return GetVector3(idx);
}

template<>
Vector4 NativeArgs::Get<Vector4>(int idx) const noexcept {
    Vector4 v{};
    luaL_checktype(L_, base_ + idx - 1, LUA_TTABLE);
    lua_geti(L_, base_ + idx - 1, 1); v.x = lua_tonumber(L_, -1); lua_pop(L_, 1);
    lua_geti(L_, base_ + idx - 1, 2); v.y = lua_tonumber(L_, -1); lua_pop(L_, 1);
    lua_geti(L_, base_ + idx - 1, 3); v.z = lua_tonumber(L_, -1); lua_pop(L_, 1);
    lua_geti(L_, base_ + idx - 1, 4); v.w = lua_tonumber(L_, -1); lua_pop(L_, 1);
    return v;
}

Vector3 NativeArgs::GetVector3(int idx) const noexcept {
    Vector3 v{};
    luaL_checktype(L_, base_ + idx - 1, LUA_TTABLE);
    lua_geti(L_, base_ + idx - 1, 1); v.x = lua_tonumber(L_, -1); lua_pop(L_, 1);
    lua_geti(L_, base_ + idx - 1, 2); v.y = lua_tonumber(L_, -1); lua_pop(L_, 1);
    lua_geti(L_, base_ + idx - 1, 3); v.z = lua_tonumber(L_, -1); lua_pop(L_, 1);
    return v;
}

EntityHandle NativeArgs::GetEntity(int idx) const noexcept {
    return Get<EntityHandle>(idx);
}

PlayerHandle NativeArgs::GetPlayer(int idx) const noexcept {
    return static_cast<PlayerHandle>(luaL_checkinteger(L_, base_ + idx - 1));
}

// -----------------------------------------------------------------------------
// NativeReturns Implementation
// -----------------------------------------------------------------------------
template<>
void NativeReturns::Push<bool>(bool value) noexcept {
    lua_pushboolean(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<int>(int value) noexcept {
    lua_pushinteger(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<int64>(int64 value) noexcept {
    lua_pushinteger(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<double>(double value) noexcept {
    lua_pushnumber(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<float>(float value) noexcept {
    lua_pushnumber(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<std::string_view>(std::string_view value) noexcept {
    lua_pushlstring(L_, value.data(), value.size());
    count_++;
}

template<>
void NativeReturns::Push<const char*>(const char* value) noexcept {
    lua_pushstring(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<EntityHandle>(EntityHandle value) noexcept {
    lua_pushinteger(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<Vector3>(const Vector3& value) noexcept {
    PushVector3(L_, value);
    count_++;
}

template<>
void NativeReturns::Push<Vector4>(const Vector4& value) noexcept {
    PushVector4(L_, value);
    count_++;
}

// -----------------------------------------------------------------------------
// Built-in Natives Implementation
// -----------------------------------------------------------------------------
namespace natives {

// GetCurrentResourceName
int Native_GetCurrentResourceName(lua_State* L) {
    // Implementation would get current resource from context
    lua_pushstring(L, "unknown");
    return 1;
}

// GetResourceState
int Native_GetResourceState(lua_State* L) {
    const char* name = luaL_checkstring(L, 1);
    // Check resource state
    lua_pushstring(L, "started");
    return 1;
}

// StartResource
int Native_StartResource(lua_State* L) {
    const char* name = luaL_checkstring(L, 1);
    // Start resource
    lua_pushboolean(L, 1);
    return 1;
}

// StopResource
int Native_StopResource(lua_State* L) {
    const char* name = luaL_checkstring(L, 1);
    // Stop resource
    lua_pushboolean(L, 1);
    return 1;
}

// RestartResource
int Native_RestartResource(lua_State* L) {
    const char* name = luaL_checkstring(L, 1);
    // Restart resource
    lua_pushboolean(L, 1);
    return 1;
}

// GetPlayerPed
int Native_GetPlayerPed(lua_State* L) {
    int player = luaL_checkinteger(L, 1);
    // Get ped handle
    lua_pushinteger(L, player); // placeholder
    return 1;
}

// GetPlayerName
int Native_GetPlayerName(lua_State* L) {
    int player = luaL_checkinteger(L, 1);
    lua_pushstring(L, "Player");
    return 1;
}

// GetPlayerServerId
int Native_GetPlayerServerId(lua_State* L) {
    int player = luaL_checkinteger(L, 1);
    lua_pushinteger(L, player); // placeholder
    return 1;
}

// GetPlayerFromServerId
int Native_GetPlayerFromServerId(lua_State* L) {
    int serverId = luaL_checkinteger(L, 1);
    lua_pushinteger(L, serverId); // placeholder
    return 1;
}

// DoesEntityExist
int Native_DoesEntityExist(lua_State* L) {
    EntityHandle entity = static_cast<EntityHandle>(luaL_checkinteger(L, 1));
    lua_pushboolean(L, entity != INVALID_ENTITY_HANDLE);
    return 1;
}

// GetEntityCoords
int Native_GetEntityCoords(lua_State* L) {
    EntityHandle entity = static_cast<EntityHandle>(luaL_checkinteger(L, 1));
    Vector3 coords{0, 0, 0}; // placeholder
    PushVector3(L, coords);
    return 1;
}

// SetEntityCoords
int Native_SetEntityCoords(lua_State* L) {
    EntityHandle entity = static_cast<EntityHandle>(luaL_checkinteger(L, 1));
    float x = luaL_checknumber(L, 2);
    float y = luaL_checknumber(L, 3);
    float z = luaL_checknumber(L, 4);
    // Set coords
    lua_pushboolean(L, 1);
    return 1;
}

// GetEntityModel
int Native_GetEntityModel(lua_State* L) {
    EntityHandle entity = static_cast<EntityHandle>(luaL_checkinteger(L, 1));
    lua_pushinteger(L, 0); // placeholder
    return 1;
}

// SetEntityModel
int Native_SetEntityModel(lua_State* L) {
    EntityHandle entity = static_cast<EntityHandle>(luaL_checkinteger(L, 1));
    ModelHash model = static_cast<ModelHash>(luaL_checkinteger(L, 2));
    lua_pushboolean(L, 1);
    return 1;
}

// TriggerEvent
int Native_TriggerEvent(lua_State* L) {
    const char* eventName = luaL_checkstring(L, 1);
    // Trigger event with remaining args
    lua_pushboolean(L, 1);
    return 1;
}

// TriggerServerEvent
int Native_TriggerServerEvent(lua_State* L) {
    const char* eventName = luaL_checkstring(L, 1);
    // Trigger server event
    lua_pushboolean(L, 1);
    return 1;
}

// AddEventHandler
int Native_AddEventHandler(lua_State* L) {
    const char* eventName = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    // Register handler
    lua_pushinteger(L, 1); // handler ID
    return 1;
}

// RemoveEventHandler
int Native_RemoveEventHandler(lua_State* L) {
    int handlerId = luaL_checkinteger(L, 1);
    lua_pushboolean(L, 1);
    return 1;
}

// CreatePromise
int Native_CreatePromise(lua_State* L) {
    // Create promise object
    lua_newtable(L);
    return 1;
}

// Await
int Native_Await(lua_State* L) {
    // Await promise (yield)
    return lua_yield(L, 0);
}

// CitizenAwait
int Native_CitizenAwait(lua_State* L) {
    return Native_Await(L);
}

// GetGameTimer
int Native_GetGameTimer(lua_State* L) {
    lua_pushinteger(L, static_cast<int64>(sixm::time::SteadyClock::Now() / 1000));
    return 1;
}

// GetFrameTime
int Native_GetFrameTime(lua_State* L) {
    lua_pushnumber(L, 1.0 / 60.0); // placeholder
    return 1;
}

// Print
int Native_Print(lua_State* L) {
    int n = lua_gettop(L);
    for (int i = 1; i <= n; ++i) {
        if (i > 1) lua_writestring("\t", 1);
        const char* s = lua_tostring(L, i);
        if (s) lua_writestring(s, strlen(s));
        else lua_writestring("nil", 3);
    }
    lua_writeline();
    return 0;
}

// Error
int Native_Error(lua_State* L) {
    return lua_error(L);
}

// Debug
int Native_Debug(lua_State* L) {
    const char* msg = luaL_checkstring(L, 1);
    sixm::LogManager::Instance().Log(sixm::LogCategory::Scripting, sixm::LogLevel::Debug, msg);
    return 0;
}

// Vdist
int Native_Vdist(lua_State* L) {
    float x1 = luaL_checknumber(L, 1);
    float y1 = luaL_checknumber(L, 2);
    float z1 = luaL_checknumber(L, 3);
    float x2 = luaL_checknumber(L, 4);
    float y2 = luaL_checknumber(L, 5);
    float z2 = luaL_checknumber(L, 6);
    float dx = x1 - x2;
    float dy = y1 - y2;
    float dz = z1 - z2;
    lua_pushnumber(L, std::sqrt(dx*dx + dy*dy + dz*dz));
    return 1;
}

// Vdist2
int Native_Vdist2(lua_State* L) {
    float x1 = luaL_checknumber(L, 1);
    float y1 = luaL_checknumber(L, 2);
    float z1 = luaL_checknumber(L, 3);
    float x2 = luaL_checknumber(L, 4);
    float y2 = luaL_checknumber(L, 5);
    float z2 = luaL_checknumber(L, 6);
    float dx = x1 - x2;
    float dy = y1 - y2;
    float dz = z1 - z2;
    lua_pushnumber(L, dx*dx + dy*dy + dz*dz);
    return 1;
}

// GetDistanceBetweenCoords
int Native_GetDistanceBetweenCoords(lua_State* L) {
    return Native_Vdist(L);
}

// InvokeNative
int Native_InvokeNative(lua_State* L) {
    return NativeRegistry::InvokeNative(L);
}

// GetHashKey
int Native_GetHashKey(lua_State* L) {
    const char* str = luaL_checkstring(L, 1);
    lua_pushinteger(L, sixm::RageHash64(str));
    return 1;
}

} // namespace natives

// -----------------------------------------------------------------------------
// Initialize Built-in Natives
// -----------------------------------------------------------------------------
void InitializeBuiltinNatives() noexcept {
    auto& reg = NativeRegistry::Instance();

    // Resource management
    reg.Register("GetCurrentResourceName", natives::Native_GetCurrentResourceName, "Get current resource name", true, true);
    reg.Register("GetResourceState", natives::Native_GetResourceState, "Get resource state", true, true);
    reg.Register("StartResource", natives::Native_StartResource, "Start a resource", false, true);
    reg.Register("StopResource", natives::Native_StopResource, "Stop a resource", false, true);
    reg.Register("RestartResource", natives::Native_RestartResource, "Restart a resource", false, true);

    // Player/Entity
    reg.Register("GetPlayerPed", natives::Native_GetPlayerPed, "Get player ped", true, true);
    reg.Register("GetPlayerName", natives::Native_GetPlayerName, "Get player name", true, true);
    reg.Register("GetPlayerServerId", natives::Native_GetPlayerServerId, "Get player server ID", true, true);
    reg.Register("GetPlayerFromServerId", natives::Native_GetPlayerFromServerId, "Get player from server ID", true, true);
    reg.Register("DoesEntityExist", natives::Native_DoesEntityExist, "Check if entity exists", true, true);
    reg.Register("GetEntityCoords", natives::Native_GetEntityCoords, "Get entity coordinates", true, true);
    reg.Register("SetEntityCoords", natives::Native_SetEntityCoords, "Set entity coordinates", true, true);
    reg.Register("GetEntityModel", natives::Native_GetEntityModel, "Get entity model", true, true);
    reg.Register("SetEntityModel", natives::Native_SetEntityModel, "Set entity model", true, true);

    // Events
    reg.Register("TriggerEvent", natives::Native_TriggerEvent, "Trigger event", true, true);
    reg.Register("TriggerServerEvent", natives::Native_TriggerServerEvent, "Trigger server event", true, false);
    reg.Register("AddEventHandler", natives::Native_AddEventHandler, "Add event handler", true, true);
    reg.Register("RemoveEventHandler", natives::Native_RemoveEventHandler, "Remove event handler", true, true);

    // Promises/Async
    reg.Register("CreatePromise", natives::Native_CreatePromise, "Create promise", true, true);
    reg.Register("Await", natives::Native_Await, "Await promise", true, true);
    reg.Register("CitizenAwait", natives::Native_CitizenAwait, "Citizen.Await alias", true, true);

    // Time
    reg.Register("GetGameTimer", natives::Native_GetGameTimer, "Get game timer (ms)", true, true);
    reg.Register("GetFrameTime", natives::Native_GetFrameTime, "Get frame time (s)", true, true);

    // Logging
    reg.Register("Print", natives::Native_Print, "Print to console", true, true);
    reg.Register("Error", natives::Native_Error, "Throw error", true, true);
    reg.Register("Debug", natives::Native_Debug, "Debug log", true, true);

    // Math
    reg.Register("Vdist", natives::Native_Vdist, "Distance between two points", true, true);
    reg.Register("Vdist2", natives::Native_Vdist2, "Squared distance", true, true);
    reg.Register("GetDistanceBetweenCoords", natives::Native_GetDistanceBetweenCoords, "Distance between coords", true, true);

    // Game natives
    reg.Register("InvokeNative", natives::Native_InvokeNative, "Invoke game native by hash", true, true);
    reg.Register("GetHashKey", natives::Native_GetHashKey, "Get hash of string", true, true);
}

} // namespace sixm::scripting::lua