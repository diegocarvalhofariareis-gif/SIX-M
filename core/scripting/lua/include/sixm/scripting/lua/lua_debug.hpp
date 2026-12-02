#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <unordered_map>
#include <memory>
#include <mutex>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Debugging & Profiling API
// Mirrors FiveM's debug capabilities + extensions
// -----------------------------------------------------------------------------

// Debug Hook Types
enum class HookType : int {
    Call    = LUA_HOOKCALL,
    Ret     = LUA_HOOKRET,
    Line    = LUA_HOOKLINE,
    Count   = LUA_HOOKCOUNT,
    TailRet = LUA_HOOKTAILCALL,
};

// Debug Info (Extended lua_Debug)
struct SIXM_SHARED_API DebugInfo {
    std::string source;        // Source file
    std::string short_src;     // Shortened source
    int linedefined = 0;       // Start line
    int lastlinedefined = 0;   // End line
    std::string what;          // "Lua", "C", "main", "tail"
    std::string name;          // Function name
    std::string namewhat;      // "global", "local", "method", "field", "upvalue"
    int currentline = 0;       // Current line
    int istailcall = 0;        // Is tail call
    int nups = 0;              // Number of upvalues
    int nparams = 0;           // Number of parameters
    bool isvararg = false;     // Vararg function
    std::vector<std::string> upvalues; // Upvalue names
    std::vector<std::string> locals;   // Local variable names
    std::vector<std::string> locals_values; // Local variable values (as strings)

    static DebugInfo FromLuaDebug(lua_State* L, lua_Debug* ar) noexcept;
};

// Stack Frame
struct SIXM_SHARED_API StackFrame {
    DebugInfo info;
    int level = 0;

    [[nodiscard]] std::string ToString() const noexcept;
};

// Breakpoint
struct SIXM_SHARED_API Breakpoint {
    std::string file;
    int line = 0;
    bool enabled = true;
    std::string condition; // Lua expression
    int hit_count = 0;
    ResourceID resource_id = 0;
};

// Watch Expression
struct SIXM_SHARED_API WatchExpression {
    std::string expression;
    std::string value;
    bool error = false;
    int frame_level = 0;
};

// -----------------------------------------------------------------------------
// Debug Manager
// -----------------------------------------------------------------------------
class SIXM_SHARED_API DebugManager {
    LuaRuntime* runtime_ = nullptr;
    std::vector<Breakpoint> breakpoints_;
    std::vector<WatchExpression> watches_;
    std::function<void(const DebugInfo&)> on_break_;
    std::function<void(const std::string&)> on_output_;
    std::mutex mutex_;

    // Hook state
    bool hook_active_ = false;
    HookType hook_mask_ = HookType::Line | HookType::Call | HookType::Ret;
    int hook_count_ = 0;

public:
    explicit DebugManager(LuaRuntime* runtime) : runtime_(runtime) {}

    // -------------------------------------------------------------------------
    // Breakpoints
    // -------------------------------------------------------------------------
    void AddBreakpoint(std::string_view file, int line,
                       std::string_view condition = "",
                       ResourceID resource = 0) noexcept;

    void RemoveBreakpoint(std::string_view file, int line) noexcept;
    void ToggleBreakpoint(std::string_view file, int line) noexcept;
    void ClearBreakpoints() noexcept;

    [[nodiscard]] const std::vector<Breakpoint>& GetBreakpoints() const noexcept;

    // -------------------------------------------------------------------------
    // Watch Expressions
    // -------------------------------------------------------------------------
    void AddWatch(std::string_view expression, int frame_level = 0) noexcept;
    void RemoveWatch(size_t index) noexcept;
    void UpdateWatches(lua_State* L, int frame_level) noexcept;

    [[nodiscard]] const std::vector<WatchExpression>& GetWatches() const noexcept;

    // -------------------------------------------------------------------------
    // Stack Inspection
    // -------------------------------------------------------------------------
    [[nodiscard]] std::vector<StackFrame> GetStackTrace(lua_State* L, int max_depth = 100) const noexcept;
    [[nodiscard]] std::string GetStackTraceString(lua_State* L, int max_depth = 100) const noexcept;

    // -------------------------------------------------------------------------
    // Variable Inspection
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<std::string> GetLocal(lua_State* L, int level, int index) const noexcept;
    [[nodiscard]] Result<std::string> GetUpvalue(lua_State* L, int func_index, int index) const noexcept;
    [[nodiscard]] Result<std::string> GetGlobal(lua_State* L, std::string_view name) const noexcept;
    [[nodiscard]] Result<std::string> Evaluate(lua_State* L, std::string_view expr, int level = 0) const noexcept;

    // -------------------------------------------------------------------------
    // Step Control
    // -------------------------------------------------------------------------
    void StepInto(lua_State* L) noexcept;
    void StepOver(lua_State* L) noexcept;
    void StepOut(lua_State* L) noexcept;
    void Continue(lua_State* L) noexcept;
    void Pause(lua_State* L) noexcept;

    // -------------------------------------------------------------------------
    // Hook Management
    // -------------------------------------------------------------------------
    void SetHook(HookType mask, int count = 0) noexcept;
    void RemoveHook() noexcept;
    [[nodiscard]] bool IsHookActive() const noexcept { return hook_active_; }

    // Called from Lua hook
    static void HookCallback(lua_State* L, lua_Debug* ar);

    // -------------------------------------------------------------------------
    // Callbacks
    // -------------------------------------------------------------------------
    void SetOnBreak(std::function<void(const DebugInfo&)> cb) noexcept { on_break_ = std::move(cb); }
    void SetOnOutput(std::function<void(const std::string&)> cb) noexcept { on_output_ = std::move(cb); }

    // -------------------------------------------------------------------------
    // Profiling
    // -------------------------------------------------------------------------
    struct ProfileSample {
        std::string function;
        std::string file;
        int line = 0;
        int count = 0;
        double total_time_ms = 0;
        double self_time_ms = 0;
    };

    void StartProfiling() noexcept;
    void StopProfiling() noexcept;
    [[nodiscard]] std::vector<ProfileSample> GetProfileData() const noexcept;
    void ResetProfileData() noexcept;
};

// -----------------------------------------------------------------------------
// Console/REPL
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LuaConsole {
    LuaState* state_ = nullptr;
    std::vector<std::string> history_;
    size_t history_pos_ = 0;
    std::function<void(std::string_view)> on_output_;

public:
    explicit LuaConsole(LuaState* state) : state_(state) {}

    // Execute a line of code
    [[nodiscard]] Result<std::vector<LuaValue>> Execute(std::string_view code) noexcept;

    // Multi-line input support
    [[nodiscard]] bool IsComplete(std::string_view code) const noexcept;

    // History
    void AddHistory(std::string_view line) noexcept;
    [[nodiscard]] std::string_view GetHistory(int offset) const noexcept;

    // Completion
    [[nodiscard]] std::vector<std::string> Complete(std::string_view prefix) const noexcept;

    void SetOutputCallback(std::function<void(std::string_view)> cb) noexcept { on_output_ = std::move(cb); }
};

// -----------------------------------------------------------------------------
// Debug API (Exposed to Lua)
// -----------------------------------------------------------------------------
namespace lua_api {

int DebugTraceback(lua_State* L);
int DebugGetInfo(lua_State* L);
int DebugGetLocal(lua_State* L);
int DebugSetLocal(lua_State* L);
int DebugGetUpvalue(lua_State* L);
int DebugSetUpvalue(lua_State* L);
int DebugGetMetatable(lua_State* L);
int DebugSetMetatable(lua_State* L);
int DebugGetRegistry(lua_State* L);
int DebugGetHook(lua_State* L);
int DebugSetHook(lua_State* L);
int DebugGetStack(lua_State* L);

void RegisterDebugAPI(LuaState* L) noexcept;

} // namespace lua_api

} // namespace sixm::scripting::lua