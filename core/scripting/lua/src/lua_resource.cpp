#include <sixm/scripting/lua/lua_resource.hpp>
#include <sixm/scripting/lua/lua_runtime.hpp>
#include <sixm/scripting/lua/lua_events.hpp>
#include <sixm/fs.hpp>
#include <fstream>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// ResourceManifest Implementation
// -----------------------------------------------------------------------------
Result<ResourceManifest> ResourceManifest::Parse(LuaState* L, std::string_view content,
                                                  std::filesystem::path base_path) {
    ResourceManifest manifest;

    // Load and execute the manifest
    int result = L->LoadBuffer(content, "sixmanifest.lua");
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    result = L->PCall(0, 1, 0);
    if (result != LUA_OK) {
        return ErrorCode::ScriptError;
    }

    // Manifest should return a table
    if (!L->IsTable(-1)) {
        L->PopError();
        return ErrorCode::InvalidArgument;
    }

    // Parse fields
    auto get_string = [L](std::string_view key, std::string& out, std::string_view def = "") {
        L->GetField(-1, key);
        if (L->IsString(-1)) out = L->ToString(-1);
        else out = std::string(def);
        L->PopError();
    };

    auto get_string_array = [L](std::string_view key, std::vector<std::string>& out) {
        L->GetField(-1, key);
        if (L->IsTable(-1)) {
            size_t len = L->RawLen(-1);
            for (size_t i = 1; i <= len; ++i) {
                L->RawGetI(-1, static_cast<int64>(i));
                if (L->IsString(-1)) out.push_back(L->ToString(-1));
                L->PopError();
            }
        }
        L->PopError();
    };

    get_string("name", manifest.name);
    get_string("version", manifest.version, "1.0.0");
    get_string("description", manifest.description);
    get_string("author", manifest.author);
    get_string("client_script", manifest.client_script);
    get_string("server_script", manifest.server_script);
    get_string("fx_version", manifest.fx_version, "sixm");
    get_string("game", manifest.game, "gta6");
    get_string("lua_version", manifest.lua_version, "5.4");

    get_string_array("client_scripts", manifest.client_scripts);
    get_string_array("server_scripts", manifest.server_scripts);
    get_string_array("shared_scripts", manifest.shared_scripts);
    get_string_array("files", manifest.files);
    get_string_array("data_files", manifest.data_files);
    get_string_array("ui_page", manifest.ui_page);
    get_string_array("dependencies", manifest.dependencies);
    get_string_array("optional_dependencies", manifest.optional_dependencies);
    get_string_array("exports", manifest.exports);
    get_string_array("server_exports", manifest.server_exports);
    get_string_array("imports", manifest.imports);

    // Parse boolean flags
    L->GetField(-1, "client_only");
    if (L->IsBoolean(-1)) manifest.client_only = L->ToBoolean(-1);
    L->PopError();

    L->GetField(-1, "server_only");
    if (L->IsBoolean(-1)) manifest.server_only = L->ToBoolean(-1);
    L->PopError();

    L->GetField(-1, "is_onesync");
    if (L->IsBoolean(-1)) manifest.is_onesync = L->ToBoolean(-1);
    L->PopError();

    L->GetField(-1, "onesync");
    if (L->IsString(-1)) manifest.onesync = L->ToString(-1);
    L->PopError();

    L->PopError(); // Pop manifest table

    return manifest;
}

// -----------------------------------------------------------------------------
// Resource Implementation
// -----------------------------------------------------------------------------
Resource::Resource(ResourceID id, std::string_view name, std::filesystem::path path)
    : id_(id), name_(name), path_(std::move(path)) {}

Resource::~Resource() {
    Cleanup();
}

Result<void> Resource::Load(LuaRuntime* runtime) {
    // Read manifest
    auto manifest_path = path_ / "sixmanifest.lua";
    auto content = fs::ReadFile(manifest_path.string());
    if (!content) {
        // Try fxmanifest.lua for compatibility
        manifest_path = path_ / "fxmanifest.lua";
        content = fs::ReadFile(manifest_path.string());
        if (!content) return ErrorCode::NotFound;
    }

    // Create temporary state for parsing
    LuaState temp_state(0, "manifest_parser");
    temp_state.OpenLibs();
    auto parse_result = ResourceManifest::Parse(&temp_state, *content, path_);
    if (!parse_result) return parse_result.error();

    manifest_ = std::move(*parse_result);
    state_ = ResourceState::Stopped;
    return Success();
}

Result<void> Resource::Start() {
    if (state_ == ResourceState::Running) return Success();

    state_ = ResourceState::Starting;

    // Create Lua state for this resource
    // This would be done via LuaRuntime

    // Run scripts
    auto result = RunSharedScripts();
    if (!result) return result;

    result = RunClientScripts();
    if (!result) return result;

    result = RunServerScripts();
    if (!result) return result;

    // Trigger onResourceStart
    // EventSystem would handle this

    state_ = ResourceState::Running;
    return Success();
}

Result<void> Resource::Stop() {
    if (state_ == ResourceState::Stopped) return Success();

    state_ = ResourceState::Stopping;

    // Trigger onResourceStop

    // Cleanup
    Cleanup();

    state_ = ResourceState::Stopped;
    return Success();
}

Result<void> Resource::Restart() {
    auto result = Stop();
    if (!result) return result;
    return Start();
}

Result<void> Resource::RunScript(LuaState* L, std::string_view script_path) {
    auto full_path = path_ / script_path;
    auto content = fs::ReadFile(full_path.string());
    if (!content) return ErrorCode::NotFound;

    int result = L->LoadBuffer(*content, script_path);
    if (result != LUA_OK) {
        const char* err = lua_tostring(L->Get(), -1);
        error_message_ = err ? err : "Unknown script error";
        L->PopError();
        return ErrorCode::ScriptError;
    }

    result = L->PCall(0, 0, 0);
    if (result != LUA_OK) {
        const char* err = lua_tostring(L->Get(), -1);
        error_message_ = err ? err : "Unknown runtime error";
        L->PopError();
        return ErrorCode::ScriptError;
    }

    return Success();
}

Result<void> Resource::RunClientScripts() {
    // Would need client Lua state
    if (manifest_.client_script.empty() && manifest_.client_scripts.empty()) return Success();

    // Run single client script
    if (!manifest_.client_script.empty()) {
        // Run on client state
    }

    // Run multiple client scripts
    for (const auto& script : manifest_.client_scripts) {
        // Run on client state
    }

    return Success();
}

Result<void> Resource::RunServerScripts() {
    if (manifest_.server_script.empty() && manifest_.server_scripts.empty()) return Success();

    if (!manifest_.server_script.empty()) {
        // Run on server state
    }

    for (const auto& script : manifest_.server_scripts) {
        // Run on server state
    }

    return Success();
}

Result<void> Resource::RunSharedScripts() {
    for (const auto& script : manifest_.shared_scripts) {
        // Run on both client and server states
    }
    return Success();
}

void Resource::RegisterExport(std::string_view name, int handler_ref, bool is_server) {
    if (is_server) {
        server_exports_[std::string(name)] = handler_ref;
    } else {
        client_exports_[std::string(name)] = handler_ref;
    }
}

void Resource::UnregisterExport(std::string_view name, bool is_server) {
    if (is_server) {
        server_exports_.erase(std::string(name));
    } else {
        client_exports_.erase(std::string(name));
    }
}

Result<std::vector<LuaValue>> Resource::CallExport(std::string_view name,
                                                    std::vector<LuaValue> args,
                                                    bool is_server) {
    const auto& exports = is_server ? server_exports_ : client_exports_;
    auto it = exports.find(name);
    if (it == exports.end()) return ErrorCode::NotFound;

    LuaState* L = is_server ? server_state_ : client_state_;
    if (!L) return ErrorCode::InvalidArgument;

    L->RawGetI(LUA_REGISTRYINDEX, it->second);
    if (!L->IsFunction(-1)) {
        L->PopError();
        return ErrorCode::InvalidArgument;
    }

    for (auto& arg : args) {
        arg.Push();
    }

    int result = L->PCall(static_cast<int>(args.size()), LUA_MULTRET, 0);
    if (result != LUA_OK) {
        const char* err = lua_tostring(L->Get(), -1);
        L->PopError();
        return ErrorCode::ScriptError;
    }

    std::vector<LuaValue> results;
    int nresults = L->GetTop();
    for (int i = 1; i <= nresults; ++i) {
        results.emplace_back(L, i);
    }
    L->SetTop(0);

    return results;
}

bool Resource::HasExport(std::string_view name, bool is_server) const {
    const auto& exports = is_server ? server_exports_ : client_exports_;
    return exports.find(name) != exports.end();
}

void Resource::AddEventHandler(std::string_view event, int handler_ref) {
    event_handlers_.emplace_back(event, handler_ref);
}

void Resource::RemoveEventHandler(std::string_view event) {
    event_handlers_.erase(
        std::remove_if(event_handlers_.begin(), event_handlers_.end(),
            [&event](const auto& p) { return p.first == event; }),
        event_handlers_.end());
}

void Resource::AddTickHandler(int handler_ref) {
    tick_handlers_.push_back(handler_ref);
}

void Resource::RemoveTickHandler(int handler_ref) {
    tick_handlers_.erase(
        std::remove(tick_handlers_.begin(), tick_handlers_.end(), handler_ref),
        tick_handlers_.end());
}

void Resource::RunTickHandlers(float delta_time) {
    for (int ref : tick_handlers_) {
        // Call tick handler with delta_time
    }
}

void Resource::SetTimeout(int handler_ref, int64 ms) {
    timers_.push_back({handler_ref, ms, 0, false});
}

void Resource::SetInterval(int handler_ref, int64 ms) {
    timers_.push_back({handler_ref, ms, 0, true});
}

void Resource::ClearTimer(int handler_ref) {
    timers_.erase(
        std::remove_if(timers_.begin(), timers_.end(),
            [handler_ref](const Timer& t) { return t.handler_ref == handler_ref; }),
        timers_.end());
}

void Resource::UpdateTimers(int64 current_time_ms) {
    for (auto& timer : timers_) {
        if (timer.next_tick == 0) {
            timer.next_tick = current_time_ms + timer.interval_ms;
        } else if (current_time_ms >= timer.next_tick) {
            // Fire timer
            timer.next_tick = timer.repeating ? current_time_ms + timer.interval_ms : 0;
        }
    }
    // Remove one-shot timers that fired
    timers_.erase(
        std::remove_if(timers_.begin(), timers_.end(),
            [](const Timer& t) { return !t.repeating && t.next_tick == 0; }),
        timers_.end());
}

Result<std::string> Resource::ReadFile(std::string_view relative_path) const {
    auto full_path = path_ / relative_path;
    return fs::ReadFile(full_path.string());
}

Result<std::vector<uint8>> Resource::ReadFileBinary(std::string_view relative_path) const {
    auto full_path = path_ / relative_path;
    return fs::ReadFileBinary(full_path.string());
}

std::filesystem::path Resource::ResolvePath(std::string_view relative_path) const {
    return path_ / relative_path;
}

std::vector<std::filesystem::path> Resource::ListFiles(std::string_view pattern) const {
    return fs::ListDirectory((path_ / pattern).string(), true).value_or(std::vector<std::filesystem::path>{});
}

void Resource::SetNuiFocus(bool focus, bool cursor) {
    // Implementation would call NUI API
}

void Resource::SendNuiMessage(std::string_view message) {
    // Implementation would send to NUI
}

void Resource::RegisterNuiCallback(std::string_view name, int handler_ref) {
    // Store callback
}

void Resource::TriggerNuiCallback(std::string_view name, std::string_view data) {
    // Trigger callback
}

void Resource::Cleanup() {
    // Unregister exports
    // Remove event handlers
    // Clear timers
    // Close Lua states
}

} // namespace sixm::scripting::lua