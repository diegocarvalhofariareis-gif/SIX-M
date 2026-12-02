#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/scripting/lua/lua_state.hpp>
#include <sixm/fs.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <memory>
#include <filesystem>
#include <functional>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Resource Manifest (fxmanifest.lua equivalent: sixmanifest.lua)
// -----------------------------------------------------------------------------
struct ResourceManifest {
    std::string name;
    std::string version = "1.0.0";
    std::string description;
    std::string author;

    // Entry points
    std::string client_script;
    std::string server_script;
    std::vector<std::string> client_scripts;
    std::vector<std::string> server_scripts;
    std::vector<std::string> shared_scripts;

    // Files
    std::vector<std::string> files;
    std::vector<std::string> data_files;
    std::vector<std::string> ui_page;

    // Dependencies
    std::vector<std::string> dependencies;
    std::vector<std::string> optional_dependencies;

    // Export/Import
    std::vector<std::string> exports;
    std::vector<std::string> server_exports;
    std::vector<std::string> imports;

    // Configuration
    std::string fx_version = "sixm"; // "sixm" for SixM
    std::string game = "gta6"; // "gta6" for GTA VI
    std::string lua_version = "5.4";

    // Resource metadata
    bool client_only = false;
    bool server_only = false;
    bool is_onesync = true; // OneSync v2 by default
    std::string onesync = "on"; // "on", "off", "legacy"

    // Custom data
    std::unordered_map<std::string, JsonValue> custom_data;

    // Parse from sixmanifest.lua
    [[nodiscard]] static Result<ResourceManifest> Parse(LuaState* L, std::string_view content,
                                                        std::filesystem::path base_path);
};

// -----------------------------------------------------------------------------
// Resource Instance
// -----------------------------------------------------------------------------
enum class ResourceState {
    Uninitialized,
    Stopped,
    Starting,
    Running,
    Stopping,
    Error,
    Restarting,
};

class SIXM_SHARED_API Resource {
    ResourceID id_;
    std::string name_;
    std::filesystem::path path_;
    ResourceManifest manifest_;
    ResourceState state_ = ResourceState::Uninitialized;
    std::string error_message_;

    // Lua states
    LuaState* client_state_ = nullptr;
    LuaState* server_state_ = nullptr;

    // Exports
    std::unordered_map<std::string, int> client_exports_; // name -> registry ref
    std::unordered_map<std::string, int> server_exports_;

    // Event handlers registered by this resource
    std::vector<std::pair<std::string, int>> event_handlers_;

    // Tick handlers
    std::vector<int> tick_handlers_;

    // Timers
    struct Timer {
        int handler_ref;
        int64 interval_ms;
        int64 next_tick;
        bool repeating;
    };
    std::vector<Timer> timers_;

public:
    Resource(ResourceID id, std::string_view name, std::filesystem::path path);
    ~Resource();

    // -------------------------------------------------------------------------
    // Accessors
    // -------------------------------------------------------------------------
    [[nodiscard]] ResourceID GetId() const noexcept { return id_; }
    [[nodiscard]] const std::string& GetName() const noexcept { return name_; }
    [[nodiscard]] const std::filesystem::path& GetPath() const noexcept { return path_; }
    [[nodiscard]] const ResourceManifest& GetManifest() const noexcept { return manifest_; }
    [[nodiscard]] ResourceState GetState() const noexcept { return state_; }
    [[nodiscard]] const std::string& GetError() const noexcept { return error_message_; }

    [[nodiscard]] LuaState* GetClientState() noexcept { return client_state_; }
    [[nodiscard]] LuaState* GetServerState() noexcept { return server_state_; }
    [[nodiscard]] const LuaState* GetClientState() const noexcept { return client_state_; }
    [[nodiscard]] const LuaState* GetServerState() const noexcept { return server_state_; }

    // -------------------------------------------------------------------------
    // Lifecycle
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> Load(LuaRuntime* runtime) noexcept;
    [[nodiscard]] Result<void> Start() noexcept;
    [[nodiscard]] Result<void> Stop() noexcept;
    [[nodiscard]] Result<void> Restart() noexcept;

    // -------------------------------------------------------------------------
    // Script Execution
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> RunScript(LuaState* L, std::string_view script_path) noexcept;
    [[nodiscard]] Result<void> RunClientScripts() noexcept;
    [[nodiscard]] Result<void> RunServerScripts() noexcept;
    [[nodiscard]] Result<void> RunSharedScripts() noexcept;

    // -------------------------------------------------------------------------
    // Exports
    // -------------------------------------------------------------------------
    void RegisterExport(std::string_view name, int handler_ref, bool is_server = false) noexcept;
    void UnregisterExport(std::string_view name, bool is_server = false) noexcept;

    [[nodiscard]] Result<std::vector<LuaValue>> CallExport(std::string_view name,
                                                            std::vector<LuaValue> args,
                                                            bool is_server = false) noexcept;

    [[nodiscard]] bool HasExport(std::string_view name, bool is_server = false) const noexcept;

    // -------------------------------------------------------------------------
    // Event Handlers
    // -------------------------------------------------------------------------
    void AddEventHandler(std::string_view event, int handler_ref) noexcept;
    void RemoveEventHandler(std::string_view event) noexcept;

    // -------------------------------------------------------------------------
    // Tick Handlers
    // -------------------------------------------------------------------------
    void AddTickHandler(int handler_ref) noexcept;
    void RemoveTickHandler(int handler_ref) noexcept;
    void RunTickHandlers(float delta_time) noexcept;

    // -------------------------------------------------------------------------
    // Timers
    // -------------------------------------------------------------------------
    void SetTimeout(int handler_ref, int64 ms) noexcept;
    void SetInterval(int handler_ref, int64 ms) noexcept;
    void ClearTimer(int handler_ref) noexcept;
    void UpdateTimers(int64 current_time_ms) noexcept;

    // -------------------------------------------------------------------------
    // File Access (Resource-scoped)
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<std::string> ReadFile(std::string_view relative_path) const noexcept;
    [[nodiscard]] Result<std::vector<uint8>> ReadFileBinary(std::string_view relative_path) const noexcept;
    [[nodiscard]] std::filesystem::path ResolvePath(std::string_view relative_path) const noexcept;
    [[nodiscard]] std::vector<std::filesystem::path> ListFiles(std::string_view pattern = "") const noexcept;

    // -------------------------------------------------------------------------
    // NUI (Web UI)
    // -------------------------------------------------------------------------
    [[nodiscard]] bool HasUiPage() const noexcept { return !manifest_.ui_page.empty(); }
    [[nodiscard]] const std::string& GetUiPage() const noexcept { return manifest_.ui_page.empty() ? "" : manifest_.ui_page[0]; }

    void SetNuiFocus(bool focus, bool cursor) noexcept;
    void SendNuiMessage(std::string_view message) noexcept;
    void RegisterNuiCallback(std::string_view name, int handler_ref) noexcept;
    void TriggerNuiCallback(std::string_view name, std::string_view data) noexcept;

private:
    void Cleanup() noexcept;
};

// -----------------------------------------------------------------------------
// Resource Manager
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ResourceManager {
    std::unordered_map<ResourceID, std::unique_ptr<Resource>> resources_;
    std::unordered_map<std::string, ResourceID> name_to_id_;
    std::mutex mutex_;
    ResourceID next_id_ = 1;
    LuaRuntime* runtime_ = nullptr;

public:
    explicit ResourceManager(LuaRuntime* runtime) : runtime_(runtime) {}

    // Create/Load resource from path
    [[nodiscard]] Result<Resource*> LoadResource(std::filesystem::path path) noexcept;

    // Start/Stop
    [[nodiscard]] Result<void> StartResource(ResourceID id) noexcept;
    [[nodiscard]] Result<void> StopResource(ResourceID id) noexcept;
    [[nodiscard]] Result<void> RestartResource(ResourceID id) noexcept;
    [[nodiscard]] Result<void> EnsureStarted(ResourceID id) noexcept;

    // Get resource
    [[nodiscard]] Resource* GetResource(ResourceID id) noexcept;
    [[nodiscard]] Resource* GetResource(std::string_view name) noexcept;
    [[nodiscard]] const Resource* GetResource(ResourceID id) const noexcept;
    [[nodiscard]] const Resource* GetResource(std::string_view name) const noexcept;

    // Iterate
    template<typename F>
    void ForEach(F&& f) noexcept {
        std::lock_guard lock(mutex_);
        for (auto& [id, res] : resources_) {
            f(*res);
        }
    }

    // Get all running resources
    [[nodiscard]] std::vector<Resource*> GetRunningResources() noexcept;

    // Dependency resolution
    [[nodiscard]] Result<std::vector<ResourceID>> ResolveDependencies(const ResourceManifest& manifest) noexcept;

    // Tick all resources
    void Tick(float delta_time) noexcept;

    // Timer updates
    void UpdateTimers(int64 current_time_ms) noexcept;

    // Export calls
    [[nodiscard]] Result<std::vector<LuaValue>> CallExport(std::string_view resource_name,
                                                            std::string_view export_name,
                                                            std::vector<LuaValue> args,
                                                            bool is_server = false) noexcept;

} // namespace sixm::scripting::lua