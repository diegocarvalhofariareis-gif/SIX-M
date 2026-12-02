#pragma once

#include <sixm/scripting/lua/lua_state.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <lua.hpp>
#include <string>
#include <string_view>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Lua Runtime Manager
// Manages multiple Lua states (one per resource)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaRuntime {
public:
    struct Config {
        size_t max_memory_mb = 64;
        bool enable_debug = true;
        bool enable_jit = false; // LuaJIT not used, standard Lua 5.4
        std::vector<std::string> disabled_libs; // "io", "os", "debug", etc.
    };

    explicit LuaRuntime(const Config& config = {});
    ~LuaRuntime();

    // Create a new Lua state for a resource
    [[nodiscard]] Result<LuaState*> CreateState(ResourceID resource_id, std::string_view resource_name);

    // Get existing state
    [[nodiscard]] LuaState* GetState(ResourceID resource_id) noexcept;
    [[nodiscard]] const LuaState* GetState(ResourceID resource_id) const noexcept;

    // Remove state
    void RemoveState(ResourceID resource_id) noexcept;

    // Execute code in a resource's state
    [[nodiscard]] Result<std::vector<LuaValue>> Execute(ResourceID resource_id, std::string_view code, std::string_view chunk_name = "=");

    // Load and run a script file
    [[nodiscard]] Result<void> LoadFile(ResourceID resource_id, std::filesystem::path path);

    // Global configuration
    [[nodiscard]] const Config& GetConfig() const noexcept { return config_; }

    // Memory management
    void CollectGarbage() noexcept;
    [[nodiscard]] size_t GetMemoryUsage(ResourceID resource_id) const noexcept;

    // Debug hook
    using DebugHook = std::function<void(LuaState*, lua_Debug*)>;
    void SetDebugHook(DebugHook hook) noexcept;

private:
    Config config_;
    std::unordered_map<ResourceID, std::unique_ptr<LuaState>> states_;
    mutable std::mutex mutex_;
    DebugHook debug_hook_;
};

// -----------------------------------------------------------------------------
// Lua Value Wrapper (Type-Safe)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaValue {
    LuaState* state_ = nullptr;
    int index_ = 0; // Stack index or registry reference

public:
    enum class Type { Nil, Boolean, Number, String, Table, Function, Userdata, Thread, LightUserdata };

    LuaValue() = default;
    LuaValue(LuaState* L, int index) : state_(L), index_(index) {}

    [[nodiscard]] Type GetType() const noexcept;
    [[nodiscard]] bool IsNil() const noexcept;
    [[nodiscard]] bool IsBoolean() const noexcept;
    [[nodiscard]] bool IsNumber() const noexcept;
    [[nodiscard]] bool IsString() const noexcept;
    [[nodiscard]] bool IsTable() const noexcept;
    [[nodiscard]] bool IsFunction() const noexcept;

    // Getters
    [[nodiscard]] bool AsBoolean() const noexcept;
    [[nodiscard]] double AsNumber() const noexcept;
    [[nodiscard]] std::string AsString() const noexcept;
    [[nodiscard]] LuaTable AsTable() const noexcept;
    [[nodiscard]] LuaFunction AsFunction() const noexcept;

    // Table access
    [[nodiscard]] LuaValue operator[](std::string_view key) const noexcept;
    [[nodiscard]] LuaValue operator[](int key) const noexcept;

    // Function call
    [[nodiscard]] Result<std::vector<LuaValue>> Call(std::vector<LuaValue> args) const noexcept;
    [[nodiscard]] Result<std::vector<LuaValue>> PCall(std::vector<LuaValue> args) const noexcept;

    // Comparison
    [[nodiscard]] bool Equals(const LuaValue& other) const noexcept;

    // Push to stack
    void Push() const noexcept;

    // Create values
    static LuaValue Nil(LuaState* L) noexcept;
    static LuaValue Boolean(LuaState* L, bool v) noexcept;
    static LuaValue Number(LuaState* L, double v) noexcept;
    static LuaValue String(LuaState* L, std::string_view v) noexcept;
    static LuaValue Table(LuaState* L) noexcept;
    static LuaValue Function(LuaState* L, lua_CFunction fn) noexcept;
};

// -----------------------------------------------------------------------------
// Lua Table Wrapper
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaTable {
    LuaState* state_;
    int ref_; // Registry reference

public:
    LuaTable() = default;
    LuaTable(LuaState* L, int ref) : state_(L), ref_(ref) {}

    [[nodiscard]] LuaValue Get(std::string_view key) const noexcept;
    [[nodiscard]] LuaValue Get(int key) const noexcept;
    void Set(std::string_view key, const LuaValue& value) noexcept;
    void Set(int key, const LuaValue& value) noexcept;
    void Remove(std::string_view key) noexcept;
    void Remove(int key) noexcept;
    [[nodiscard]] size_t Length() const noexcept;
    [[nodiscard]] std::vector<std::pair<LuaValue, LuaValue>> Pairs() const noexcept;
    [[nodiscard]] std::vector<std::pair<int, LuaValue>> IPairs() const noexcept;
};

// -----------------------------------------------------------------------------
// Lua Function Wrapper
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaFunction {
    LuaState* state_;
    int ref_;

public:
    LuaFunction() = default;
    LuaFunction(LuaState* L, int ref) : state_(L), ref_(ref) {}

    [[nodiscard]] Result<std::vector<LuaValue>> Call(std::vector<LuaValue> args) const noexcept;
    [[nodiscard]] Result<std::vector<LuaValue>> PCall(std::vector<LuaValue> args) const noexcept;
};

// -----------------------------------------------------------------------------
// Lua Promise / Async Support (FiveM-style)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaPromise {
    LuaState* state_;
    int ref_; // Reference to promise table
    bool resolved_ = false;
    std::vector<LuaValue> result_;

public:
    LuaPromise() = default;
    LuaPromise(LuaState* L, int ref) : state_(L), ref_(ref) {}

    // Create a new promise
    static LuaPromise Create(LuaState* L) noexcept;

    // Resolve/Reject
    void Resolve(std::vector<LuaValue> values) noexcept;
    void Reject(std::string_view error) noexcept;

    // Then/Catch
    [[nodiscard]] LuaPromise Then(std::function<LuaPromise(LuaState*, std::vector<LuaValue>)> handler) noexcept;
    [[nodiscard]] LuaPromise Catch(std::function<void(std::string_view)> handler) noexcept;

    // Await (yields coroutine)
    [[nodiscard]] Result<std::vector<LuaValue>> Await() noexcept;

    [[nodiscard]] bool IsResolved() const noexcept { return resolved_; }
};

// -----------------------------------------------------------------------------
// Global Runtime Access
// -----------------------------------------------------------------------------
LuaRuntime& GetGlobalRuntime() noexcept;

} // namespace sixm::scripting::lua