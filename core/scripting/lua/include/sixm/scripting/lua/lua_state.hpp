#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/result.hpp>
#include <lua.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <memory>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Lua State Wrapper (RAII, Resource-Scoped)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaState {
    lua_State* L_ = nullptr;
    ResourceID resource_id_;
    std::string resource_name_;
    size_t memory_limit_bytes_ = 64 * 1024 * 1024;
    bool owns_state_ = true;

    // Allocator with memory limit
    static void* Allocator(void* ud, void* ptr, size_t osize, size_t nsize);

public:
    LuaState() = default;
    explicit LuaState(ResourceID id, std::string_view name, size_t mem_limit = 64 * 1024 * 1024);
    ~LuaState();

    LuaState(const LuaState&) = delete;
    LuaState& operator=(const LuaState&) = delete;
    LuaState(LuaState&& other) noexcept;
    LuaState& operator=(LuaState&& other) noexcept;

    // -------------------------------------------------------------------------
    // State Access
    // -------------------------------------------------------------------------
    [[nodiscard]] lua_State* Get() noexcept { return L_; }
    [[nodiscard]] const lua_State* Get() const noexcept { return L_; }
    [[nodiscard]] explicit operator bool() const noexcept { return L_ != nullptr; }

    [[nodiscard]] ResourceID GetResourceId() const noexcept { return resource_id_; }
    [[nodiscard]] const std::string& GetResourceName() const noexcept { return resource_name_; }

    // -------------------------------------------------------------------------
    // Memory Management
    // -------------------------------------------------------------------------
    void SetMemoryLimit(size_t bytes) noexcept { memory_limit_bytes_ = bytes; }
    [[nodiscard]] size_t GetMemoryLimit() const noexcept { return memory_limit_bytes_; }
    [[nodiscard]] size_t GetMemoryUsage() const noexcept;

    // -------------------------------------------------------------------------
    // Stack Operations
    // -------------------------------------------------------------------------
    [[nodiscard]] int GetTop() const noexcept { return lua_gettop(L_); }
    void SetTop(int top) noexcept { lua_settop(L_, top); }
    void PushValue(int index) noexcept { lua_pushvalue(L_, index); }
    void Remove(int index) noexcept { lua_remove(L_, index); }
    void Insert(int index) noexcept { lua_insert(L_, index); }
    void Replace(int index) noexcept { lua_replace(L_, index); }
    void Copy(int from, int to) noexcept { lua_copy(L_, from, to); }
    [[nodiscard]] int CheckStack(int n) noexcept { return lua_checkstack(L_, n); }

    // -------------------------------------------------------------------------
    // Type Checking
    // -------------------------------------------------------------------------
    [[nodiscard]] int Type(int index) const noexcept { return lua_type(L_, index); }
    [[nodiscard]] const char* TypeName(int index) const noexcept { return lua_typename(L_, Type(index)); }
    [[nodiscard]] bool IsNil(int index) const noexcept { return lua_isnil(L_, index); }
    [[nodiscard]] bool IsBoolean(int index) const noexcept { return lua_isboolean(L_, index); }
    [[nodiscard]] bool IsNumber(int index) const noexcept { return lua_isnumber(L_, index); }
    [[nodiscard]] bool IsString(int index) const noexcept { return lua_isstring(L_, index); }
    [[nodiscard]] bool IsTable(int index) const noexcept { return lua_istable(L_, index); }
    [[nodiscard]] bool IsFunction(int index) const noexcept { return lua_isfunction(L_, index); }
    [[nodiscard]] bool IsUserdata(int index) const noexcept { return lua_isuserdata(L_, index); }
    [[nodiscard]] bool IsThread(int index) const noexcept { return lua_isthread(L_, index); }
    [[nodiscard]] bool IsLightUserdata(int index) const noexcept { return lua_islightuserdata(L_, index); }

    // -------------------------------------------------------------------------
    // Getters
    // -------------------------------------------------------------------------
    [[nodiscard]] bool ToBoolean(int index) const noexcept { return lua_toboolean(L_, index); }
    [[nodiscard]] double ToNumber(int index) const noexcept { return lua_tonumber(L_, index); }
    [[nodiscard]] std::string ToString(int index) const noexcept {
        size_t len;
        const char* s = lua_tolstring(L_, index, &len);
        return s ? std::string(s, len) : "";
    }
    [[nodiscard]] void* ToUserdata(int index) const noexcept { return lua_touserdata(L_, index); }
    [[nodiscard]] lua_State* ToThread(int index) const noexcept { return lua_tothread(L_, index); }
    [[nodiscard]] void* ToLightUserdata(int index) const noexcept { return lua_touserdata(L_, index); }

    // -------------------------------------------------------------------------
    // Pushers
    // -------------------------------------------------------------------------
    void PushNil() noexcept { lua_pushnil(L_); }
    void PushBoolean(bool b) noexcept { lua_pushboolean(L_, b); }
    void PushNumber(double n) noexcept { lua_pushnumber(L_, n); }
    void PushInteger(int64 n) noexcept { lua_pushinteger(L_, n); }
    void PushString(std::string_view s) noexcept { lua_pushlstring(L_, s.data(), s.size()); }
    void PushString(const char* s) noexcept { lua_pushstring(L_, s); }
    void PushCFunction(lua_CFunction fn) noexcept { lua_pushcfunction(L_, fn); }
    void PushLightUserdata(void* p) noexcept { lua_pushlightuserdata(L_, p); }
    void PushThread() noexcept { lua_pushthread(L_); }

    // -------------------------------------------------------------------------
    // Table Operations
    // -------------------------------------------------------------------------
    void NewTable() noexcept { lua_newtable(L_); }
    void NewTable(int narr, int nrec) noexcept { lua_createtable(L_, narr, nrec); }
    [[nodiscard]] void GetTable(int index) noexcept { lua_gettable(L_, index); }
    [[nodiscard]] void GetField(int index, std::string_view key) noexcept { lua_getfield(L_, index, key.data()); }
    [[nodiscard]] void GetI(int index, int64 i) noexcept { lua_geti(L_, index, i); }
    void SetTable(int index) noexcept { lua_settable(L_, index); }
    void SetField(int index, std::string_view key) noexcept { lua_setfield(L_, index, key.data()); }
    void SetI(int index, int64 i) noexcept { lua_seti(L_, index, i); }
    [[nodiscard]] void RawGet(int index) noexcept { lua_rawget(L_, index); }
    [[nodiscard]] void RawGetI(int index, int64 i) noexcept { lua_rawgeti(L_, index, i); }
    void RawSet(int index) noexcept { lua_rawset(L_, index); }
    void RawSetI(int index, int64 i) noexcept { lua_rawseti(L_, index, i); }
    [[nodiscard]] size_t RawLen(int index) const noexcept { return lua_rawlen(L_, index); }

    // -------------------------------------------------------------------------
    // Function Calls
    // -------------------------------------------------------------------------
    [[nodiscard]] int PCall(int nargs, int nresults, int msgh) noexcept {
        return lua_pcall(L_, nargs, nresults, msgh);
    }

    [[nodiscard]] int Call(int nargs, int nresults) noexcept {
        lua_call(L_, nargs, nresults);
        return 0;
    }

    [[nodiscard]] int LoadBuffer(std::string_view buff, std::string_view name, std::string_view mode = "") noexcept {
        return luaL_loadbuffer(L_, buff.data(), buff.size(), name.data());
    }

    [[nodiscard]] int LoadFile(std::string_view filename) noexcept {
        return luaL_loadfile(L_, filename.data());
    }

    // -------------------------------------------------------------------------
    // Error Handling
    // -------------------------------------------------------------------------
    [[nodiscard]] std::string GetError() const noexcept {
        if (lua_isstring(L_, -1)) {
            return ToString(-1);
        }
        return "Unknown Lua error";
    }

    void PopError() noexcept { lua_pop(L_, 1); }

    // -------------------------------------------------------------------------
    // Registry / References
    // -------------------------------------------------------------------------
    [[nodiscard]] int Ref(int t = LUA_REGISTRYINDEX) noexcept { return luaL_ref(L_, t); }
    void Unref(int ref, int t = LUA_REGISTRYINDEX) noexcept { luaL_unref(L_, t, ref); }
    void RawGetI(int t, int ref) noexcept { lua_rawgeti(L_, t, ref); }

    // -------------------------------------------------------------------------
    // Metatables
    // -------------------------------------------------------------------------
    [[nodiscard]] bool GetMetatable(int index) noexcept { return lua_getmetatable(L_, index); }
    void SetMetatable(int index) noexcept { lua_setmetatable(L_, index); }

    // -------------------------------------------------------------------------
    // Upvalues
    // -------------------------------------------------------------------------
    [[nodiscard]] const char* GetUpvalue(int funcindex, int n) noexcept { return lua_getupvalue(L_, funcindex, n); }
    [[nodiscard]] const char* SetUpvalue(int funcindex, int n) noexcept { return lua_setupvalue(L_, funcindex, n); }
    [[nodiscard]] int UpvalueIndex(int i) const noexcept { return lua_upvalueindex(i); }

    // -------------------------------------------------------------------------
    // Coroutines
    // -------------------------------------------------------------------------
    [[nodiscard]] lua_State* NewThread() noexcept { return lua_newthread(L_); }
    [[nodiscard]] int Resume(lua_State* from, int nargs, int* nresults) noexcept { return lua_resume(L_, from, nargs, nresults); }
    [[nodiscard]] int Yield(int nresults) noexcept { return lua_yield(L_, nresults); }
    [[nodiscard]] bool IsYieldable() const noexcept { return lua_isyieldable(L_); }

    // -------------------------------------------------------------------------
    // Debug
    // -------------------------------------------------------------------------
    using DebugHook = int(*)(lua_State*, lua_Debug*);
    void SetHook(DebugHook fn, int mask, int count) noexcept { lua_sethook(L_, fn, mask, count); }
    [[nodiscard]] DebugHook GetHook() const noexcept { return lua_gethook(L_); }
    [[nodiscard]] int GetHookMask() const noexcept { return lua_gethookmask(L_); }
    [[nodiscard]] int GetHookCount() const noexcept { return lua_gethookcount(L_); }

    // -------------------------------------------------------------------------
    // Standard Library Loading
    // -------------------------------------------------------------------------
    void OpenLibs() noexcept { luaL_openlibs(L_); }
    void RequireF(std::string_view modname, lua_CFunction openf, int glb) noexcept {
        luaL_requiref(L_, modname.data(), openf, glb);
    }

    // -------------------------------------------------------------------------
    // Garbage Collection
    // -------------------------------------------------------------------------
    [[nodiscard]] int GC(int what, int data = 0) noexcept { return lua_gc(L_, what, data); }

    // -------------------------------------------------------------------------
    // Comparison
    // -------------------------------------------------------------------------
    [[nodiscard]] int Compare(int index1, int index2, int op) noexcept {
        return lua_compare(L_, index1, index2, op);
    }

    // -------------------------------------------------------------------------
    // Arithmetic
    // -------------------------------------------------------------------------
    void Arith(int op) noexcept { lua_arith(L_, op); }

    // -------------------------------------------------------------------------
    // Len
    // -------------------------------------------------------------------------
    void Len(int index) noexcept { lua_len(L_, index); }

    // -------------------------------------------------------------------------
    // Concat
    // -------------------------------------------------------------------------
    void Concat(int n) noexcept { lua_concat(L_, n); }

}; // class LuaState

} // namespace sixm::scripting::lua