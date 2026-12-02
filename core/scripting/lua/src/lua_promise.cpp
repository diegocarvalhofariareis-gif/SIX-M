#include <sixm/scripting/lua/lua_promise.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// PromiseState Implementation
// -----------------------------------------------------------------------------
void PromiseState::Resolve(std::vector<LuaValue> values) noexcept {
    std::lock_guard lock(mutex);
    if (status != Status::Pending) return;
    status = Status::Resolved;
    result = std::move(values);
    ExecuteContinuations(nullptr); // Would need LuaState in real impl
}

void PromiseState::Reject(std::string_view err) noexcept {
    std::lock_guard lock(mutex);
    if (status != Status::Pending) return;
    status = Status::Rejected;
    error = err;
    ExecuteContinuations(nullptr);
}

void PromiseState::ExecuteContinuations(LuaState* L) noexcept {
    for (auto& cont : continuations) {
        if (status == Status::Resolved) {
            if (cont.then_handler) {
                auto next = cont.then_handler(L, result);
                if (auto next_state = cont.next_promise.lock()) {
                    if (next.IsResolved()) {
                        next_state->Resolve(next.GetResult());
                    } else if (next.IsRejected()) {
                        next_state->Reject(next.GetError());
                    }
                }
            }
        } else if (status == Status::Rejected) {
            if (cont.catch_handler) {
                cont.catch_handler(error);
            }
            if (auto next_state = cont.next_promise.lock()) {
                next_state->Reject(error);
            }
        }
        if (cont.finally_handler) {
            cont.finally_handler();
        }
    }
    continuations.clear();
}

// -----------------------------------------------------------------------------
// LuaPromise Implementation
// -----------------------------------------------------------------------------
LuaPromise LuaPromise::Create(LuaState* L) {
    auto state = std::make_shared<PromiseState>();
    // Store in registry for GC tracking
    int ref = luaL_ref(L, LUA_REGISTRYINDEX);
    return LuaPromise(state);
}

void LuaPromise::Resolve(std::vector<LuaValue> values) noexcept {
    if (state_) state_->Resolve(std::move(values));
}

void LuaPromise::Reject(std::string_view error) noexcept {
    if (state_) state_->Reject(error);
}

LuaPromise LuaPromise::Then(std::function<LuaPromise(LuaState*, std::vector<LuaValue>)> handler) noexcept {
    auto next_state = std::make_shared<PromiseState>();
    if (state_) {
        std::lock_guard lock(state_->mutex);
        state_->continuations.push_back({
            .then_handler = std::move(handler),
            .next_promise = next_state
        });
    }
    return LuaPromise(next_state);
}

LuaPromise LuaPromise::Catch(std::function<void(std::string_view)> handler) noexcept {
    if (state_) {
        std::lock_guard lock(state_->mutex);
        state_->continuations.push_back({
            .catch_handler = std::move(handler)
        });
    }
    return *this;
}

LuaPromise LuaPromise::Finally(std::function<void()> handler) noexcept {
    if (state_) {
        std::lock_guard lock(state_->mutex);
        state_->continuations.push_back({
            .finally_handler = std::move(handler)
        });
    }
    return *this;
}

Result<std::vector<LuaValue>> LuaPromise::Await(LuaState* L) noexcept {
    if (!state_) return ErrorCode::InvalidArgument;
    if (state_->status == Status::Resolved) return state_->result;
    if (state_->status == Status::Rejected) return ErrorCode::ScriptError;

    // Yield coroutine until resolved
    // This would integrate with CoroutineManager
    return ErrorCode::NotImplemented;
}

bool LuaPromise::IsPending() const noexcept {
    return state_ && state_->status == Status::Pending;
}

bool LuaPromise::IsResolved() const noexcept {
    return state_ && state_->status == Status::Resolved;
}

bool LuaPromise::IsRejected() const noexcept {
    return state_ && state_->status == Status::Rejected;
}

const std::vector<LuaValue>& LuaPromise::GetResult() const noexcept {
    static const std::vector<LuaValue> empty;
    return state_ ? state_->result : empty;
}

std::string LuaPromise::GetError() const noexcept {
    return state_ ? state_->error : "";
}

LuaPromise LuaPromise::Resolved(LuaState* L, std::vector<LuaValue> values) noexcept {
    auto p = Create(L);
    p.Resolve(std::move(values));
    return p;
}

LuaPromise LuaPromise::Rejected(LuaState* L, std::string_view error) noexcept {
    auto p = Create(L);
    p.Reject(error);
    return p;
}

LuaPromise LuaPromise::All(LuaState* L, std::vector<LuaPromise> promises) noexcept {
    auto p = Create(L);
    // Would implement Promise.all logic
    return p;
}

LuaPromise LuaPromise::Race(LuaState* L, std::vector<LuaPromise> promises) noexcept {
    auto p = Create(L);
    // Would implement Promise.race logic
    return p;
}

// -----------------------------------------------------------------------------
// CoroutineManager Implementation
// -----------------------------------------------------------------------------
CoroutineManager::CoroutineManager(LuaRuntime* runtime) : runtime_(runtime) {}

lua_State* CoroutineManager::CreateCoroutine(LuaState* L, int func_index) {
    lua_State* thread = lua_newthread(L);
    int ref = luaL_ref(L, LUA_REGISTRYINDEX);
    coroutines_.push_back({thread, ref, nullptr, true});
    return thread;
}

Result<std::vector<LuaValue>> CoroutineManager::Resume(lua_State* thread,
                                                        std::vector<LuaValue> args) {
    int nargs = static_cast<int>(args.size());
    for (auto& arg : args) {
        arg.Push(); // Would need to push to thread's stack
    }
    int nresults;
    int status = lua_resume(thread, nullptr, nargs, &nresults);
    if (status == LUA_OK || status == LUA_YIELD) {
        std::vector<LuaValue> results;
        // Collect results from thread stack
        return results;
    }
    return ErrorCode::ScriptError;
}

void CoroutineManager::YieldOnPromise(lua_State* thread, std::shared_ptr<PromiseState> promise) {
    // Find coroutine and set waiting_on
    for (auto& coro : coroutines_) {
        if (coro.thread == thread) {
            coro.waiting_on = promise;
            break;
        }
    }
    lua_yield(thread, 0);
}

void CoroutineManager::Tick() noexcept {
    // Check resolved promises and resume coroutines
    for (auto& coro : coroutines_) {
        if (coro.waiting_on && coro.waiting_on->status != PromiseState::Status::Pending) {
            // Resume coroutine
            int nresults;
            lua_resume(coro.thread, nullptr, 0, &nresults);
            coro.waiting_on.reset();
        }
    }
}

void CoroutineManager::CollectGarbage() noexcept {
    coroutines_.erase(
        std::remove_if(coroutines_.begin(), coroutines_.end(),
            [](const Coroutine& c) { return !c.active; }),
        coroutines_.end());
}

// -----------------------------------------------------------------------------
// Citizen API Implementation
// -----------------------------------------------------------------------------
namespace citizen {

int Await(lua_State* L) {
    // Implementation would await promise
    return lua_yield(L, 0);
}

int CreateThread(lua_State* L) {
    luaL_checktype(L, 1, LUA_TFUNCTION);
    // Create coroutine
    lua_newthread(L);
    lua_pushvalue(L, 1);
    lua_xmove(L, lua_tothread(L, -1), 1);
    return 1;
}

int CreateThreadNow(lua_State* L) {
    luaL_checktype(L, 1, LUA_TFUNCTION);
    lua_newthread(L);
    lua_pushvalue(L, 1);
    lua_xmove(L, lua_tothread(L, -1), 1);
    // Resume immediately
    int nargs = lua_gettop(L) - 2;
    for (int i = 2; i <= nargs + 1; ++i) {
        lua_pushvalue(L, i);
    }
    lua_resume(lua_tothread(L, -1), L, nargs, nullptr);
    return 1;
}

int Wait(lua_State* L) {
    int ms = luaL_checkinteger(L, 1);
    // Yield for ms milliseconds
    return lua_yield(L, 0);
}

int InvokeFunctionReference(lua_State* L) {
    int ref = luaL_checkinteger(L, 1);
    lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
    int nargs = lua_gettop(L) - 1;
    lua_call(L, nargs, LUA_MULTRET);
    return lua_gettop(L);
}

} // namespace citizen

// -----------------------------------------------------------------------------
// Lua API Registration
// -----------------------------------------------------------------------------
namespace lua_api {

int PromiseCreate(lua_State* L) {
    LuaPromise p = LuaPromise::Create(GetStateFromLua(L));
    // Push promise table
    lua_newtable(L);
    return 1;
}

int PromiseResolve(lua_State* L) {
    return 0;
}

int PromiseReject(lua_State* L) {
    return 0;
}

int PromiseThen(lua_State* L) {
    return 0;
}

int PromiseCatch(lua_State* L) {
    return 0;
}

int PromiseFinally(lua_State* L) {
    return 0;
}

int PromiseAwait(lua_State* L) {
    return citizen::Await(L);
}

int PromiseAll(lua_State* L) {
    return 0;
}

int PromiseRace(lua_State* L) {
    return 0;
}

int CitizenAwait(lua_State* L) {
    return citizen::Await(L);
}

int CitizenCreateThread(lua_State* L) {
    return citizen::CreateThread(L);
}

int CitizenCreateThreadNow(lua_State* L) {
    return citizen::CreateThreadNow(L);
}

int CitizenWait(lua_State* L) {
    return citizen::Wait(L);
}

int CitizenInvokeFunctionReference(lua_State* L) {
    return citizen::InvokeFunctionReference(L);
}

void RegisterPromiseAPI(LuaState* L) noexcept {
    lua_newtable(L);
    lua_pushcfunction(L, PromiseCreate); lua_setfield(L, -2, "new");
    lua_pushcfunction(L, PromiseResolve); lua_setfield(L, -2, "resolve");
    lua_pushcfunction(L, PromiseReject); lua_setfield(L, -2, "reject");
    lua_pushcfunction(L, PromiseAll); lua_setfield(L, -2, "all");
    lua_pushcfunction(L, PromiseRace); lua_setfield(L, -2, "race");

    // Promise prototype methods
    lua_newtable(L);
    lua_pushcfunction(L, PromiseThen); lua_setfield(L, -2, "then");
    lua_pushcfunction(L, PromiseCatch); lua_setfield(L, -2, "catch");
    lua_pushcfunction(L, PromiseFinally); lua_setfield(L, -2, "finally");
    lua_pushcfunction(L, PromiseAwait); lua_setfield(L, -2, "await");
    lua_setfield(L, -2, "prototype");

    lua_setglobal(L, "Promise");

    // Citizen namespace
    lua_newtable(L);
    lua_pushcfunction(L, CitizenAwait); lua_setfield(L, -2, "Await");
    lua_pushcfunction(L, CitizenCreateThread); lua_setfield(L, -2, "CreateThread");
    lua_pushcfunction(L, CitizenCreateThreadNow); lua_setfield(L, -2, "CreateThreadNow");
    lua_pushcfunction(L, CitizenWait); lua_setfield(L, -2, "Wait");
    lua_pushcfunction(L, CitizenInvokeFunctionReference); lua_setfield(L, -2, "InvokeFunctionReference");
    lua_setglobal(L, "Citizen");
}

} // namespace lua_api

} // namespace sixm::scripting::lua