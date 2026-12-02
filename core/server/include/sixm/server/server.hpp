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

namespace sixm::server {

// -----------------------------------------------------------------------------
// SixM Dedicated Server
// -----------------------------------------------------------------------------

class SIXM_SHARED_API Server {
public:
    struct Config {
        std::string endpoint = "0.0.0.0:30120"; // bind address
        std::string hostname = "SixM Server";
        uint32 max_clients = 128;
        std::string gametype = "freeroam";
        std::string mapname = "gta6";
        std::string resources_path = "resources";
        std::string database = "sqlite://data/server.db";
        std::string log_path = "logs";
        std::string rcon_password;
        uint16 rcon_port = 30121;
        bool onesync_enabled = true;
        std::string onesync_mode = "on"; // on, off, legacy
        uint32 tick_rate = 50;
        size_t max_memory_mb = 4096;
        bool dev_mode = false;
        bool announce = true; // Master server
        std::string master_server = "master.sixm.dev";
    };

    explicit Server(const Config& config);
    ~Server();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    Server(Server&&) noexcept = default;
    Server& operator=(Server&&) noexcept = default;

    // -------------------------------------------------------------------------
    // Lifecycle
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> Initialize() noexcept;
    [[nodiscard]] Result<void> Start() noexcept;
    void Stop(std::string_view reason = "Server shutting down") noexcept;
    void Shutdown() noexcept;

    // Main loop (blocking)
    void Run() noexcept;

    // Tick (for embedding)
    [[nodiscard]] Result<void> Tick(float delta_time) noexcept;

    // -------------------------------------------------------------------------
    // State
    // -------------------------------------------------------------------------
    enum class State {
        Stopped,
        Initializing,
        Starting,
        Running,
        Stopping,
        Error,
    };

    [[nodiscard]] State GetState() const noexcept;
    [[nodiscard]] const Config& GetConfig() const noexcept;

    // -------------------------------------------------------------------------
    // Callbacks
    // -------------------------------------------------------------------------
    using StateChangeCallback = std::function<void(State, State)>;
    using PlayerConnectCallback = std::function<bool(PlayerHandle, std::string_view, std::string_view)>; // return false to reject
    using PlayerDisconnectCallback = std::function<void(PlayerHandle, std::string_view)>;
    using ChatCallback = std::function<void(PlayerHandle, std::string_view)>;
    using CommandCallback = std::function<void(PlayerHandle, std::string_view, std::vector<std::string>)>;
    using ResourceCallback = std::function<void(std::string_view, bool)>; // name, success
    using ConsoleCallback = std::function<void(std::string_view)>;

    void OnStateChange(StateChangeCallback cb) noexcept;
    void OnPlayerConnecting(PlayerConnectCallback cb) noexcept;
    void OnPlayerConnected(PlayerDisconnectCallback cb) noexcept; // actually connected
    void OnPlayerDisconnected(PlayerDisconnectCallback cb) noexcept;
    void OnChatMessage(ChatCallback cb) noexcept;
    void OnCommand(CommandCallback cb) noexcept;
    void OnResourceStart(ResourceCallback cb) noexcept;
    void OnResourceStop(ResourceCallback cb) noexcept;
    void OnConsoleOutput(ConsoleCallback cb) noexcept;

    // -------------------------------------------------------------------------
    // Subsystem Access
    // -------------------------------------------------------------------------
    class GameLoop* GetGameLoop() noexcept;
    class Database* GetDatabase() noexcept;
    class AdminManager* GetAdmin() noexcept;
    class ResourceManager* GetResourceManager() noexcept;
    class PlayerManager* GetPlayerManager() noexcept;
    class Console* GetConsole() noexcept;
    class RconServer* GetRcon() noexcept;
    class Metrics* GetMetrics() noexcept;

    // -------------------------------------------------------------------------
    // Resource Management
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> LoadResource(std::string_view name) noexcept;
    [[nodiscard]] Result<void> StartResource(std::string_view name) noexcept;
    [[nodiscard]] Result<void> StopResource(std::string_view name) noexcept;
    [[nodiscard]] Result<void> RestartResource(std::string_view name) noexcept;
    [[nodiscard]] Result<void> EnsureResource(std::string_view name) noexcept;
    [[nodiscard]] Result<std::vector<LuaValue>> CallExport(std::string_view resource,
                                                            std::string_view export_name,
                                                            std::vector<LuaValue> args) noexcept;

    // -------------------------------------------------------------------------
    // Player Management
    // -------------------------------------------------------------------------
    [[nodiscard]] size_t GetPlayerCount() const noexcept;
    [[nodiscard]] std::vector<PlayerHandle> GetPlayers() const noexcept;
    void KickPlayer(PlayerHandle player, std::string_view reason) noexcept;
    void BanPlayer(PlayerHandle player, std::string_view reason, int64 duration_ms = -1) noexcept;
    void UnbanPlayer(std::string_view identifier) noexcept;
    void SendChatMessage(PlayerHandle player, std::string_view message) noexcept;
    void BroadcastChatMessage(std::string_view message) noexcept;

    // -------------------------------------------------------------------------
    // RCON
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> ExecuteRconCommand(std::string_view command, std::string& output) noexcept;

    // -------------------------------------------------------------------------
    // Console
    // -------------------------------------------------------------------------
    void ExecuteCommand(std::string_view command) noexcept;
    void PrintToConsole(std::string_view message) noexcept;

    // -------------------------------------------------------------------------
    // Metrics
    // -------------------------------------------------------------------------
    struct MetricsSnapshot {
        uint64 uptime_ms = 0;
        size_t player_count = 0;
        size_t max_players = 0;
        float tick_rate = 0;
        float avg_tick_ms = 0;
        uint64 bytes_sent = 0;
        uint64 bytes_recv = 0;
        size_t resources_running = 0;
        size_t memory_used_mb = 0;
    };
    [[nodiscard]] MetricsSnapshot GetMetricsSnapshot() const noexcept;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

// -----------------------------------------------------------------------------
// Global Server Access
// -----------------------------------------------------------------------------
Server* GetServer() noexcept;
void SetGlobalServer(std::unique_ptr<Server> server) noexcept;

// -----------------------------------------------------------------------------
// Entry Point
// -----------------------------------------------------------------------------
int ServerMain(int argc, char* argv[]) noexcept;

} // namespace sixm::server