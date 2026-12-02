#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <string>
#include <string_view>
#include <functional>
#include <memory>
#include <atomic>

namespace sixm::client {

// -----------------------------------------------------------------------------
// SixM Client Main Class
// Entry point for client-side functionality
// -----------------------------------------------------------------------------

class SIXM_SHARED_API Client {
public:
    struct Config {
        std::string server_endpoint; // "host:port"
        std::string player_name;
        std::string player_identifier; // Rockstar license
        std::string game_path; // Auto-detected if empty
        std::string resources_path;
        std::string cache_path;
        std::string log_path;
        bool auto_connect = false;
        bool dev_mode = false;
        bool headless = false; // For testing/CI
        uint32 tick_rate = 60;
        size_t max_memory_mb = 2048;
    };

    explicit Client(const Config& config);
    ~Client();

    // Non-copyable, movable
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    Client(Client&&) noexcept = default;
    Client& operator=(Client&&) noexcept = default;

    // -------------------------------------------------------------------------
    // Lifecycle
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> Initialize() noexcept;
    [[nodiscard]] Result<void> Connect() noexcept;
    void Disconnect(std::string_view reason = "Disconnected") noexcept;
    void Shutdown() noexcept;

    // Main loop (blocking)
    void Run() noexcept;

    // Tick (for embedding in existing loop)
    [[nodiscard]] Result<void> Tick(float delta_time) noexcept;

    // -------------------------------------------------------------------------
    // State
    // -------------------------------------------------------------------------
    enum class State {
        Uninitialized,
        Initializing,
        Ready,
        Connecting,
        Connected,
        Loading,
        Playing,
        Disconnecting,
        Disconnected,
        Error,
    };

    [[nodiscard]] State GetState() const noexcept;
    [[nodiscard]] const Config& GetConfig() const noexcept;

    // -------------------------------------------------------------------------
    // Callbacks
    // -------------------------------------------------------------------------
    using StateChangeCallback = std::function<void(State old_state, State new_state)>;
    using ConnectionCallback = std::function<void(bool success, std::string_view error)>;
    using ChatCallback = std::function<void(std::string_view author, std::string_view message)>;
    using ConsoleCallback = std::function<void(std::string_view message)>;
    using CrashCallback = std::function<void(std::string_view crash_dump)>;

    void OnStateChange(StateChangeCallback cb) noexcept;
    void OnConnectionResult(ConnectionCallback cb) noexcept;
    void OnChatMessage(ChatCallback cb) noexcept;
    void OnConsoleOutput(ConsoleCallback cb) noexcept;
    void OnCrash(CrashCallback cb) noexcept;

    // -------------------------------------------------------------------------
    // Subsystem Access
    // -------------------------------------------------------------------------
    class GameHook* GetGameHook() noexcept;
    class Renderer* GetRenderer() noexcept;
    class Input* GetInput() noexcept;
    class Audio* GetAudio() noexcept;
    class Nui* GetNui() noexcept;
    class Overlay* GetOverlay() noexcept;

    class ScriptingManager* GetScripting() noexcept;
    class NetworkManager* GetNetwork() noexcept;
    class StreamingManager* GetStreaming() noexcept;

    // -------------------------------------------------------------------------
    // Resource Management (Client-side)
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> LoadResource(std::string_view name) noexcept;
    [[nodiscard]] Result<void> StartResource(std::string_view name) noexcept;
    [[nodiscard]] Result<void> StopResource(std::string_view name) noexcept;
    [[nodiscard]] Result<std::vector<LuaValue>> CallExport(std::string_view resource,
                                                            std::string_view export_name,
                                                            std::vector<LuaValue> args) noexcept;

    // -------------------------------------------------------------------------
    // Chat / Console
    // -------------------------------------------------------------------------
    void SendChatMessage(std::string_view message) noexcept;
    void ExecuteCommand(std::string_view command) noexcept;
    void PrintToConsole(std::string_view message) noexcept;

    // -------------------------------------------------------------------------
    // Crash Handling
    // -------------------------------------------------------------------------
    void SetCrashHandler() noexcept;
    [[nodiscard]] std::string GenerateCrashReport() const noexcept;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

// -----------------------------------------------------------------------------
// Global Client Access (Singleton)
// -----------------------------------------------------------------------------
Client* GetClient() noexcept;
void SetGlobalClient(std::unique_ptr<Client> client) noexcept;

// -----------------------------------------------------------------------------
// Entry Point
// -----------------------------------------------------------------------------
int ClientMain(int argc, char* argv[]) noexcept;

} // namespace sixm::client