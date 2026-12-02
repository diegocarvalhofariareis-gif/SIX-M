#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <functional>
#include <vector>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Native Function Registration (Mirrors FiveM's Natives System)
// -----------------------------------------------------------------------------
struct NativeInfo {
    std::string name;
    std::string hash; // 64-bit hash as string
    lua_CFunction func;
    std::string description;
    bool is_client = true;
    bool is_server = true;
};

class SIXM_SHARED_API NativeRegistry {
    std::unordered_map<uint64, NativeInfo> natives_by_hash_;
    std::unordered_map<std::string, uint64> hash_by_name_;
    std::mutex mutex_;

public:
    static NativeRegistry& Instance() noexcept;

    // Register a native function
    void Register(uint64 hash, std::string_view name, lua_CFunction func,
                  std::string_view desc = "", bool client = true, bool server = true);

    // Register by name (hash computed automatically)
    void Register(std::string_view name, lua_CFunction func,
                  std::string_view desc = "", bool client = true, bool server = true);

    // Find native by hash
    [[nodiscard]] const NativeInfo* FindByHash(uint64 hash) const noexcept;

    // Find native by name
    [[nodiscard]] const NativeInfo* FindByName(std::string_view name) const noexcept;

    // Get hash for name
    [[nodiscard]] uint64 GetHash(std::string_view name) const noexcept;

    // Invoke native by hash (from Lua)
    static int InvokeNative(lua_State* L);

    // Iterate all natives
    template<typename F>
    void ForEach(F&& f) const {
        for (const auto& [hash, info] : natives_by_hash_) {
            f(hash, info);
        }
    }
};

// -----------------------------------------------------------------------------
// Native Declaration Macro
// -----------------------------------------------------------------------------
#define SIXM_NATIVE(name) \
    static int Native_##name(lua_State* L)

#define SIXM_REGISTER_NATIVE(name, desc, client, server) \
    namespace { \
        struct NativeRegistrar_##name { \
            NativeRegistrar_##name() { \
                sixm::scripting::lua::NativeRegistry::Instance().Register( \
                    #name, Native_##name, desc, client, server); \
            } \
        } registrar_##name; \
    }

// -----------------------------------------------------------------------------
// Argument Helpers (Type-Safe Native Arguments)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API NativeArgs {
    lua_State* L_;
    int base_;
    int count_;

public:
    NativeArgs(lua_State* L, int base = 1) : L_(L), base_(base), count_(lua_gettop(L) - base + 1) {}

    [[nodiscard]] int Count() const noexcept { return count_; }

    template<typename T>
    [[nodiscard]] T Get(int idx) const noexcept;

    // Specializations
    template<> [[nodiscard]] bool Get<bool>(int idx) const noexcept;
    template<> [[nodiscard]] int Get<int>(int idx) const noexcept;
    template<> [[nodiscard]] int64 Get<int64>(int idx) const noexcept;
    template<> [[nodiscard]] double Get<double>(int idx) const noexcept;
    template<> [[nodiscard]] float Get<float>(int idx) const noexcept;
    template<> [[nodiscard]] std::string Get<std::string>(int idx) const noexcept;
    template<> [[nodiscard]] std::string_view Get<std::string_view>(int idx) const noexcept;
    template<> [[nodiscard]] EntityHandle Get<EntityHandle>(int idx) const noexcept;
    template<> [[nodiscard]] Vector3 Get<Vector3>(int idx) const noexcept;
    template<> [[nodiscard]] Vector4 Get<Vector4>(int idx) const noexcept;

    // Vector3 as 3 numbers
    [[nodiscard]] Vector3 GetVector3(int idx) const noexcept;

    // Entity handle
    [[nodiscard]] EntityHandle GetEntity(int idx) const noexcept;

    // Player handle
    [[nodiscard]] PlayerHandle GetPlayer(int idx) const noexcept;
};

// -----------------------------------------------------------------------------
// Return Helpers
// -----------------------------------------------------------------------------
class SIXM_SHARED_API NativeReturns {
    lua_State* L_;
    int count_ = 0;

public:
    explicit NativeReturns(lua_State* L) : L_(L) {}

    template<typename T>
    void Push(T value) noexcept;

    template<> void Push<bool>(bool value) noexcept;
    template<> void Push<int>(int value) noexcept;
    template<> void Push<int64>(int64 value) noexcept;
    template<> void Push<double>(double value) noexcept;
    template<> void Push<float>(float value) noexcept;
    template<> void Push<std::string_view>(std::string_view value) noexcept;
    template<> void Push<const char*>(const char* value) noexcept;
    template<> void Push<EntityHandle>(EntityHandle value) noexcept;
    template<> void Push<Vector3>(const Vector3& value) noexcept;
    template<> void Push<Vector4>(const Vector4& value) noexcept;

    [[nodiscard]] int Count() const noexcept { return count_; }
};

// -----------------------------------------------------------------------------
// Vector3/Vector4 Push Helpers (for natives returning vectors)
// -----------------------------------------------------------------------------
inline void PushVector3(lua_State* L, const Vector3& v) noexcept {
    lua_createtable(L, 3, 0);
    lua_pushnumber(L, v.x); lua_rawseti(L, -2, 1);
    lua_pushnumber(L, v.y); lua_rawseti(L, -2, 2);
    lua_pushnumber(L, v.z); lua_rawseti(L, -2, 3);
}

inline void PushVector4(lua_State* L, const Vector4& v) noexcept {
    lua_createtable(L, 4, 0);
    lua_pushnumber(L, v.x); lua_rawseti(L, -2, 1);
    lua_pushnumber(L, v.y); lua_rawseti(L, -2, 2);
    lua_pushnumber(L, v.z); lua_rawseti(L, -2, 3);
    lua_pushnumber(L, v.w); lua_rawseti(L, -2, 4);
}

inline Vector3 GetVector3(lua_State* L, int idx) noexcept {
    Vector3 v{};
    lua_geti(L, idx, 1); v.x = lua_tonumber(L, -1); lua_pop(L, 1);
    lua_geti(L, idx, 2); v.y = lua_tonumber(L, -1); lua_pop(L, 1);
    lua_geti(L, idx, 3); v.z = lua_tonumber(L, -1); lua_pop(L, 1);
    return v;
}

// -----------------------------------------------------------------------------
// Built-in Natives (Core SixM API)
// -----------------------------------------------------------------------------
namespace natives {

// Resource management
SIXM_NATIVE(GetCurrentResourceName);
SIXM_NATIVE(GetResourceState);
SIXM_NATIVE(StartResource);
SIXM_NATIVE(StopResource);
SIXM_NATIVE(RestartResource);

// Player/Entity
SIXM_NATIVE(GetPlayerPed);
SIXM_NATIVE(GetPlayerName);
SIXM_NATIVE(GetPlayerServerId);
SIXM_NATIVE(GetPlayerFromServerId);
SIXM_NATIVE(DoesEntityExist);
SIXM_NATIVE(GetEntityCoords);
SIXM_NATIVE(SetEntityCoords);
SIXM_NATIVE(GetEntityModel);
SIXM_NATIVE(SetEntityModel);

// Events
SIXM_NATIVE(TriggerEvent);
SIXM_NATIVE(TriggerServerEvent);
SIXM_NATIVE(AddEventHandler);
SIXM_NATIVE(RemoveEventHandler);

// Promises/Async
SIXM_NATIVE(CreatePromise);
SIXM_NATIVE(Await);
SIXM_NATIVE(CitizenAwait);

// Time
SIXM_NATIVE(GetGameTimer);
SIXM_NATIVE(GetFrameTime);

// Logging
SIXM_NATIVE(Print);
SIXM_NATIVE(Error);
SIXM_NATIVE(Debug);

// Math
SIXM_NATIVE(Vdist);
SIXM_NATIVE(Vdist2);
SIXM_NATIVE(GetDistanceBetweenCoords);

// Invoking game natives
SIXM_NATIVE(InvokeNative);
SIXM_NATIVE(GetHashKey);

} // namespace natives

// -----------------------------------------------------------------------------
// Initialize all built-in natives
// -----------------------------------------------------------------------------
void InitializeBuiltinNatives() noexcept;

} // namespace sixm::scripting::lua