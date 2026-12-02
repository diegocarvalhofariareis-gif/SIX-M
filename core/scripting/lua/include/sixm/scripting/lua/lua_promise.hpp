#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <string>
#include <string_view>
#include <functional>
#include <vector>
#include <memory>
#include <mutex>
#include <queue>
#include <coroutine>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Promise/Future Implementation (C++20 Coroutines + Lua Integration)
// Mirrors FiveM's Citizen.Await / Promise pattern
// -----------------------------------------------------------------------------

// Forward declaration
struct PromiseState;

class SIXM_SHARED_API LuaPromise {
    std::shared_ptr<PromiseState> state_;

public:
    LuaPromise() = default;
    explicit LuaPromise(std::shared_ptr<PromiseState> state) : state_(std::move(state)) {}

    // Create a new pending promise
    static LuaPromise Create(LuaState* L);

    // Resolve with values
    void Resolve(std::vector<LuaValue> values) noexcept;

    // Reject with error
    void Reject(std::string_view error) noexcept;

    // Then handler (returns new promise)
    [[nodiscard]] LuaPromise Then(std::function<LuaPromise(LuaState*, std::vector<LuaValue>)> handler) noexcept;

    // Catch handler
    [[nodiscard]] LuaPromise Catch(std::function<void(std::string_view)> handler) noexcept;

    // Finally handler
    [[nodiscard]] LuaPromise Finally(std::function<void()> handler) noexcept;

    // Await (yields current coroutine)
    [[nodiscard]] Result<std::vector<LuaValue>> Await(LuaState* L) noexcept;

    // Check state
    [[nodiscard]] bool IsPending() const noexcept;
    [[nodiscard]] bool IsResolved() const noexcept;
    [[nodiscard]] bool IsRejected() const noexcept;

    // Get result (only valid if resolved)
    [[nodiscard]] const std::vector<LuaValue>& GetResult() const noexcept;

    // Get error (only valid if rejected)
    [[nodiscard]] std::string GetError() const noexcept;

    // Static helpers
    [[nodiscard]] static LuaPromise Resolved(LuaState* L, std::vector<LuaValue> values) noexcept;
    [[nodiscard]] static LuaPromise Rejected(LuaState* L, std::string_view error) noexcept;
    [[nodiscard]] static LuaPromise All(LuaState* L, std::vector<LuaPromise> promises) noexcept;
    [[nodiscard]] static LuaPromise Race(LuaState* L, std::vector<LuaPromise> promises) noexcept;
};

// -----------------------------------------------------------------------------
// Promise State (Internal)
// -----------------------------------------------------------------------------
struct PromiseState {
    enum class Status { Pending, Resolved, Rejected } status = Status::Pending;

    std::vector<LuaValue> result;
    std::string error;

    struct Continuation {
        std::function<LuaPromise(LuaState*, std::vector<LuaValue>)> then_handler;
        std::function<void(std::string_view)> catch_handler;
        std::function<void()> finally_handler;
        std::weak_ptr<PromiseState> next_promise;
    };

    std::vector<Continuation> continuations;
    std::mutex mutex;

    void Resolve(std::vector<LuaValue> values) noexcept;
    void Reject(std::string_view err) noexcept;
    void ExecuteContinuations(LuaState* L) noexcept;
};

// -----------------------------------------------------------------------------
// Lua Coroutine Integration
// -----------------------------------------------------------------------------
class SIXM_SHARED_API CoroutineManager {
    struct Coroutine {
        lua_State* thread = nullptr;
        int thread_ref = 0;
        std::shared_ptr<PromiseState> waiting_on;
        bool active = false;
    };

    std::vector<Coroutine> coroutines_;
    std::mutex mutex_;
    LuaRuntime* runtime_ = nullptr;

public:
    explicit CoroutineManager(LuaRuntime* runtime) : runtime_(runtime) {}

    // Create a new coroutine from a Lua function
    [[nodiscard]] lua_State* CreateCoroutine(LuaState* L, int func_index);

    // Resume a coroutine
    [[nodiscard]] Result<std::vector<LuaValue>> Resume(lua_State* thread,
                                                        std::vector<LuaValue> args);

    // Yield current coroutine (waiting on promise)
    void YieldOnPromise(lua_State* thread, std::shared_ptr<PromiseState> promise);

    // Tick all coroutines (check for resolved promises)
    void Tick() noexcept;

    // Clean up finished coroutines
    void CollectGarbage() noexcept;
};

// -----------------------------------------------------------------------------
// Citizen.Await Implementation
// -----------------------------------------------------------------------------
namespace citizen {

// Citizen.Await(promise) - yields until promise resolves
int Await(lua_State* L);

// Citizen.CreateThread(function) - creates and starts a coroutine
int CreateThread(lua_State* L);

// Citizen.CreateThreadNow(function, ...) - creates and immediately runs
int CreateThreadNow(lua_State* L);

// Citizen.Wait(ms) - yields for specified milliseconds
int Wait(lua_State* L);

// Citizen.InvokeFunctionReference(ref, args...) - calls a function ref
int InvokeFunctionReference(lua_State* L);

} // namespace citizen

// -----------------------------------------------------------------------------
// Lua API Registration
// -----------------------------------------------------------------------------
namespace lua_api {

int PromiseCreate(lua_State* L);
int PromiseResolve(lua_State* L);
int PromiseReject(lua_State* L);
int PromiseThen(lua_State* L);
int PromiseCatch(lua_State* L);
int PromiseFinally(lua_State* L);
int PromiseAwait(lua_State* L);
int PromiseAll(lua_State* L);
int PromiseRace(lua_State* L);

int CitizenAwait(lua_State* L);
int CitizenCreateThread(lua_State* L);
int CitizenCreateThreadNow(lua_State* L);
int CitizenWait(lua_State* L);
int CitizenInvokeFunctionReference(lua_State* L);

void RegisterPromiseAPI(LuaState* L) noexcept;

} // namespace lua_api

} // namespace sixm::scripting::lua