#include <sixm/scripting/lua/lua_debug.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <sstream>
#include <iomanip>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// DebugInfo Implementation
// -----------------------------------------------------------------------------
DebugInfo DebugInfo::FromLuaDebug(lua_State* L, lua_Debug* ar) noexcept {
    DebugInfo info;
    lua_getinfo(L, "nSlfu", ar);

    info.source = ar->source ? ar->source : "";
    info.short_src = ar->short_src ? ar->short_src : "";
    info.linedefined = ar->linedefined;
    info.lastlinedefined = ar->lastlinedefined;
    info.what = ar->what ? ar->what : "";
    info.name = ar->name ? ar->name : "";
    info.namewhat = ar->namewhat ? ar->namewhat : "";
    info.currentline = ar->currentline;
    info.istailcall = ar->istailcall;
    info.nups = ar->nups;
    info.nparams = ar->nparams;
    info.isvararg = ar->isvararg;

    // Get upvalues
    for (int i = 1; i <= ar->nups; ++i) {
        const char* name = lua_getupvalue(L, 0, i); // Would need function index
        if (name) info.upvalues.push_back(name);
    }

    // Get locals
    int level = 0;
    lua_Debug ar2;
    while (lua_getstack(L, level++, &ar2)) {
        lua_getinfo(L, "l", &ar2);
        // Local variables would need lua_getlocal
    }

    return info;
}

// -----------------------------------------------------------------------------
// StackFrame Implementation
// -----------------------------------------------------------------------------
std::string StackFrame::ToString() const noexcept {
    std::ostringstream oss;
    oss << std::setw(4) << level << ": ";
    if (!info.name.empty()) {
        oss << info.name << " ";
    }
    oss << info.short_src << ":" << info.currentline;
    return oss.str();
}

// -----------------------------------------------------------------------------
// DebugManager Implementation
// -----------------------------------------------------------------------------
DebugManager::DebugManager(LuaRuntime* runtime) : runtime_(runtime) {}

void DebugManager::AddBreakpoint(std::string_view file, int line,
                                  std::string_view condition,
                                  ResourceID resource) noexcept {
    std::lock_guard lock(mutex_);
    Breakpoint bp;
    bp.file = file;
    bp.line = line;
    bp.condition = condition;
    bp.resource_id = resource;
    breakpoints_.push_back(bp);
}

void DebugManager::RemoveBreakpoint(std::string_view file, int line) noexcept {
    std::lock_guard lock(mutex_);
    breakpoints_.erase(
        std::remove_if(breakpoints_.begin(), breakpoints_.end(),
            [&file, line](const Breakpoint& bp) {
                return bp.file == file && bp.line == line;
            }),
        breakpoints_.end());
}

void DebugManager::ToggleBreakpoint(std::string_view file, int line) noexcept {
    std::lock_guard lock(mutex_);
    for (auto& bp : breakpoints_) {
        if (bp.file == file && bp.line == line) {
            bp.enabled = !bp.enabled;
            return;
        }
    }
    // Add if not found
    Breakpoint bp;
    bp.file = file;
    bp.line = line;
    bp.enabled = true;
    breakpoints_.push_back(bp);
}

void DebugManager::ClearBreakpoints() noexcept {
    std::lock_guard lock(mutex_);
    breakpoints_.clear();
}

const std::vector<Breakpoint>& DebugManager::GetBreakpoints() const noexcept {
    return breakpoints_;
}

void DebugManager::AddWatch(std::string_view expression, int frame_level) noexcept {
    std::lock_guard lock(mutex_);
    WatchExpression watch;
    watch.expression = expression;
    watch.frame_level = frame_level;
    watches_.push_back(watch);
}

void DebugManager::RemoveWatch(size_t index) noexcept {
    std::lock_guard lock(mutex_);
    if (index < watches_.size()) {
        watches_.erase(watches_.begin() + index);
    }
}

void DebugManager::UpdateWatches(lua_State* L, int frame_level) noexcept {
    std::lock_guard lock(mutex_);
    for (auto& watch : watches_) {
        if (watch.frame_level == frame_level || watch.frame_level == -1) {
            // Evaluate expression
            // watch.value = Evaluate(L, watch.expression, frame_level).value_or("error");
        }
    }
}

const std::vector<WatchExpression>& DebugManager::GetWatches() const noexcept {
    return watches_;
}

std::vector<StackFrame> DebugManager::GetStackTrace(lua_State* L, int max_depth) const noexcept {
    std::vector<StackFrame> frames;
    lua_Debug ar;
    int level = 0;

    while (lua_getstack(L, level, &ar) && level < max_depth) {
        lua_getinfo(L, "nSl", &ar);
        StackFrame frame;
        frame.level = level;
        frame.info = DebugInfo::FromLuaDebug(L, &ar);
        frames.push_back(frame);
        ++level;
    }

    return frames;
}

std::string DebugManager::GetStackTraceString(lua_State* L, int max_depth) const noexcept {
    auto frames = GetStackTrace(L, max_depth);
    std::ostringstream oss;
    for (const auto& frame : frames) {
        oss << frame.ToString() << "\n";
    }
    return oss.str();
}

Result<std::string> DebugManager::GetLocal(lua_State* L, int level, int index) const noexcept {
    lua_Debug ar;
    if (!lua_getstack(L, level, &ar)) return ErrorCode::InvalidArgument;
    const char* name = lua_getlocal(L, &ar, index);
    if (!name) return ErrorCode::NotFound;
    lua_pop(L, 1); // Pop value
    return std::string(name);
}

Result<std::string> DebugManager::GetUpvalue(lua_State* L, int func_index, int index) const noexcept {
    const char* name = lua_getupvalue(L, func_index, index);
    if (!name) return ErrorCode::NotFound;
    lua_pop(L, 1);
    return std::string(name);
}

Result<std::string> DebugManager::GetGlobal(lua_State* L, std::string_view name) const noexcept {
    lua_getglobal(L, name.data());
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return ErrorCode::NotFound;
    }
    std::string value = lua_tostring(L, -1) ? lua_tostring(L, -1) : "";
    lua_pop(L, 1);
    return value;
}

Result<std::string> DebugManager::Evaluate(lua_State* L, std::string_view expr, int level) const noexcept {
    // Would need to compile and run expression in context
    return ErrorCode::NotImplemented;
}

void DebugManager::StepInto(lua_State* L) noexcept {
    // Set hook for line stepping
    SetHook(HookType::Line, 0);
}

void DebugManager::StepOver(lua_State* L) noexcept {
    // Set hook for next line in same or higher frame
    SetHook(HookType::Line | HookType::Ret, 0);
}

void DebugManager::StepOut(lua_State* L) noexcept {
    // Set hook for return from current frame
    SetHook(HookType::Ret, 0);
}

void DebugManager::Continue(lua_State* L) noexcept {
    RemoveHook();
}

void DebugManager::Pause(lua_State* L) noexcept {
    // Trigger debug hook
    SetHook(HookType::Line | HookType::Call | HookType::Ret, 0);
}

void DebugManager::SetHook(HookType mask, int count) noexcept {
    std::lock_guard lock(mutex_);
    hook_mask_ = mask;
    hook_count_ = count;
    hook_active_ = true;
    // In production, set hook on all Lua states
}

void DebugManager::RemoveHook() noexcept {
    std::lock_guard lock(mutex_);
    hook_active_ = false;
    // Remove hook from all Lua states
}

void DebugManager::HookCallback(lua_State* L, lua_Debug* ar) {
    // Check breakpoints
    auto* manager = GetDebugManager(); // Would need global access
    if (!manager) return;

    // Check if current location has breakpoint
    // If so, pause and call on_break callback
}

void DebugManager::SetOnBreak(std::function<void(const DebugInfo&)> cb) noexcept {
    on_break_ = std::move(cb);
}

void DebugManager::SetOnOutput(std::function<void(const std::string&)> cb) noexcept {
    on_output_ = std::move(cb);
}

void DebugManager::StartProfiling() noexcept {
    // Enable profiling hook
    SetHook(HookType::Count, 1000);
}

void DebugManager::StopProfiling() noexcept {
    RemoveHook();
}

std::vector<DebugManager::ProfileSample> DebugManager::GetProfileData() const noexcept {
    return {};
}

void DebugManager::ResetProfileData() noexcept {
    // Clear profile data
}

// -----------------------------------------------------------------------------
// LuaConsole Implementation
// -----------------------------------------------------------------------------
LuaConsole::LuaConsole(LuaState* state) : state_(state) {}

Result<std::vector<LuaValue>> LuaConsole::Execute(std::string_view code) {
    int result = state_->LoadBuffer(code, "=console");
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }
    result = state_->PCall(0, LUA_MULTRET, 0);
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    std::vector<LuaValue> results;
    int nresults = state_->GetTop();
    for (int i = 1; i <= nresults; ++i) {
        results.emplace_back(state_, i);
    }
    state_->SetTop(0);

    if (on_output_) {
        for (auto& r : results) {
            on_output_(r.AsString());
        }
    }

    return results;
}

bool LuaConsole::IsComplete(std::string_view code) const {
    // Check if code is complete (balanced brackets, etc.)
    int balance = 0;
    for (char c : code) {
        if (c == '(' || c == '{' || c == '[') balance++;
        else if (c == ')' || c == '}' || c == ']') balance--;
    }
    return balance == 0;
}

void LuaConsole::AddHistory(std::string_view line) {
    if (!line.empty() && (history_.empty() || history_.back() != line)) {
        history_.push_back(std::string(line));
        history_pos_ = history_.size();
    }
}

std::string_view LuaConsole::GetHistory(int offset) const {
    if (history_.empty()) return "";
    size_t idx = history_pos_ + offset;
    if (idx >= history_.size()) return "";
    return history_[idx];
}

std::vector<std::string> LuaConsole::Complete(std::string_view prefix) const {
    std::vector<std::string> completions;
    // Would search globals, keywords, etc.
    return completions;
}

// -----------------------------------------------------------------------------
// Lua Debug API
// -----------------------------------------------------------------------------
namespace lua_api {

int DebugTraceback(lua_State* L) {
    const char* msg = luaL_optstring(L, 1, nullptr);
    int level = luaL_optinteger(L, 2, 1);
    luaL_traceback(L, L, msg, level);
    return 1;
}

int DebugGetInfo(lua_State* L) {
    lua_Debug ar;
    int level = luaL_checkinteger(L, 1);
    const char* what = luaL_optstring(L, 2, "nSlfu");

    if (!lua_getstack(L, level, &ar)) return 0;
    lua_getinfo(L, what, &ar);

    lua_newtable(L);
    lua_pushstring(L, ar.name ? ar.name : ""); lua_setfield(L, -2, "name");
    lua_pushstring(L, ar.namewhat ? ar.namewhat : ""); lua_setfield(L, -2, "namewhat");
    lua_pushstring(L, ar.what ? ar.what : ""); lua_setfield(L, -2, "what");
    lua_pushstring(L, ar.source ? ar.source : ""); lua_setfield(L, -2, "source");
    lua_pushstring(L, ar.short_src ? ar.short_src : ""); lua_setfield(L, -2, "short_src");
    lua_pushinteger(L, ar.linedefined); lua_setfield(L, -2, "linedefined");
    lua_pushinteger(L, ar.lastlinedefined); lua_setfield(L, -2, "lastlinedefined");
    lua_pushinteger(L, ar.currentline); lua_setfield(L, -2, "currentline");
    lua_pushinteger(L, ar.nups); lua_setfield(L, -2, "nups");
    lua_pushinteger(L, ar.nparams); lua_setfield(L, -2, "nparams");
    lua_pushboolean(L, ar.isvararg); lua_setfield(L, -2, "isvararg");
    lua_pushboolean(L, ar.istailcall); lua_setfield(L, -2, "istailcall");
    return 1;
}

int DebugGetLocal(lua_State* L) {
    int level = luaL_checkinteger(L, 1);
    int index = luaL_checkinteger(L, 2);

    lua_Debug ar;
    if (!lua_getstack(L, level, &ar)) return 0;
    const char* name = lua_getlocal(L, &ar, index);
    if (!name) return 0;

    lua_pushstring(L, name);
    return 2; // name + value
}

int DebugSetLocal(lua_State* L) {
    int level = luaL_checkinteger(L, 1);
    int index = luaL_checkinteger(L, 2);

    lua_Debug ar;
    if (!lua_getstack(L, level, &ar)) return 0;
    const char* name = lua_setlocal(L, &ar, index);
    return name ? 1 : 0;
}

int DebugGetUpvalue(lua_State* L) {
    int func_index = luaL_checkinteger(L, 1);
    int index = luaL_checkinteger(L, 2);

    const char* name = lua_getupvalue(L, func_index, index);
    if (!name) return 0;

    lua_pushstring(L, name);
    return 2;
}

int DebugSetUpvalue(lua_State* L) {
    int func_index = luaL_checkinteger(L, 1);
    int index = luaL_checkinteger(L, 2);

    const char* name = lua_setupvalue(L, func_index, index);
    return name ? 1 : 0;
}

int DebugGetMetatable(lua_State* L) {
    luaL_checkany(L, 1);
    if (!lua_getmetatable(L, 1)) return 0;
    return 1;
}

int DebugSetMetatable(lua_State* L) {
    luaL_checkany(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    lua_setmetatable(L, 1);
    return 1;
}

int DebugGetRegistry(lua_State* L) {
    lua_pushvalue(L, LUA_REGISTRYINDEX);
    return 1;
}

int DebugGetHook(lua_State* L) {
    lua_gethook(L);
    return 1;
}

int DebugSetHook(lua_State* L) {
    lua_sethook(L, luaL_checkinteger(L, 1), luaL_checkinteger(L, 2), luaL_checkinteger(L, 3));
    return 0;
}

int DebugGetStack(lua_State* L) {
    int max_depth = luaL_optinteger(L, 1, 100);
    lua_Debug ar;
    int level = 0;

    lua_newtable(L);
    while (lua_getstack(L, level, &ar) && level < max_depth) {
        lua_getinfo(L, "nSl", &ar);
        lua_newtable(L);
        lua_pushstring(L, ar.name ? ar.name : ""); lua_setfield(L, -2, "name");
        lua_pushstring(L, ar.short_src ? ar.short_src : ""); lua_setfield(L, -2, "source");
        lua_pushinteger(L, ar.currentline); lua_setfield(L, -2, "line");
        lua_rawseti(L, -2, level + 1);
        ++level;
    }
    return 1;
}

void RegisterDebugAPI(LuaState* L) noexcept {
    lua_newtable(L);
    lua_pushcfunction(L->Get(), DebugTraceback); lua_setfield(L->Get(), -2, "traceback");
    lua_pushcfunction(L->Get(), DebugGetInfo); lua_setfield(L->Get(), -2, "getinfo");
    lua_pushcfunction(L->Get(), DebugGetLocal); lua_setfield(L->Get(), -2, "getlocal");
    lua_pushcfunction(L->Get(), DebugSetLocal); lua_setfield(L->Get(), -2, "setlocal");
    lua_pushcfunction(L->Get(), DebugGetUpvalue); lua_setfield(L->Get(), -2, "getupvalue");
    lua_pushcfunction(L->Get(), DebugSetUpvalue); lua_setfield(L->Get(), -2, "setupvalue");
    lua_pushcfunction(L->Get(), DebugGetMetatable); lua_setfield(L->Get(), -2, "getmetatable");
    lua_pushcfunction(L->Get(), DebugSetMetatable); lua_setfield(L->Get(), -2, "setmetatable");
    lua_pushcfunction(L->Get(), DebugGetRegistry); lua_setfield(L->Get(), -2, "getregistry");
    lua_pushcfunction(L->Get(), DebugGetHook); lua_setfield(L->Get(), -2, "gethook");
    lua_pushcfunction(L->Get(), DebugSetHook); lua_setfield(L->Get(), -2, "sethook");
    lua_pushcfunction(L->Get(), DebugGetStack); lua_setfield(L->Get(), -2, "getstack");
    lua_setglobal(L->Get(), "debug");
}

} // namespace lua_api

} // namespace sixm::scripting::lua