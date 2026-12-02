#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <memory>
#include <filesystem>

namespace sixm::launcher {

// -----------------------------------------------------------------------------
// Game Detection (Steam, Epic, Rockstar, Standalone)
// -----------------------------------------------------------------------------
struct GameInstallation {
    enum class Platform {
        Unknown,
        Steam,
        Epic,
        Rockstar,
        Standalone,
    };

    Platform platform = Platform::Unknown;
    std::filesystem::path install_path;
    std::filesystem::path executable_path;
    std::string version;
    std::string build_id;
    bool is_valid = false;
    std::string error_message;
};

class SIXM_SHARED_API GameDetector {
public:
    // Detect all GTA VI installations
    [[nodiscard]] static std::vector<GameInstallation> DetectAll() noexcept;

    // Detect specific platform
    [[nodiscard]] static GameInstallation DetectSteam() noexcept;
    [[nodiscard]] static GameInstallation DetectEpic() noexcept;
    [[nodiscard]] static GameInstallation DetectRockstar() noexcept;

    // Validate installation
    [[nodiscard]] static bool Validate(const GameInstallation& install) noexcept;

    // Get recommended launch arguments
    [[nodiscard]] static std::vector<std::string> GetLaunchArgs(
        const GameInstallation& install,
        std::string_view server_endpoint = "") noexcept;
};

// -----------------------------------------------------------------------------
// Auto Updater (Client/Server/Launcher)
// -----------------------------------------------------------------------------
struct UpdateInfo {
    std::string version;
    std::string channel; // stable, beta, dev
    std::string release_notes;
    std::string download_url;
    std::string sha256;
    int64 size_bytes = 0;
    int64 release_date = 0;
    bool mandatory = false;
    std::string min_version; // Minimum version required
};

struct UpdateProgress {
    enum class Stage {
        Checking,
        Downloading,
        Verifying,
        Installing,
        Complete,
        Error,
    };

    Stage stage = Stage::Checking;
    float progress = 0.0f; // 0.0 - 1.0
    int64 bytes_downloaded = 0;
    int64 total_bytes = 0;
    std::string status_message;
    std::string error_message;
};

using UpdateCallback = std::function<void(const UpdateProgress&)>;

class SIXM_SHARED_API AutoUpdater {
    std::string current_version_;
    std::string update_channel_;
    std::string api_endpoint_;
    std::filesystem::path install_path_;
    UpdateCallback progress_callback_;

public:
    AutoUpdater(std::string_view current_version,
                std::string_view channel,
                std::string_view api_endpoint,
                std::filesystem::path install_path);

    // Check for updates
    [[nodiscard]] Result<UpdateInfo> CheckForUpdates() noexcept;

    // Download and install update
    [[nodiscard]] Result<void> DownloadAndInstall(const UpdateInfo& info,
                                                   UpdateCallback callback = {}) noexcept;

    // Background check (non-blocking)
    void CheckAsync(UpdateCallback callback) noexcept;

    // Rollback to previous version
    [[nodiscard]] Result<void> Rollback() noexcept;

    // Get current version
    [[nodiscard]] const std::string& GetCurrentVersion() const noexcept { return current_version_; }

    // Set channel
    void SetChannel(std::string_view channel) noexcept { update_channel_ = channel; }
};

// -----------------------------------------------------------------------------
// Server Browser (Master Server Integration)
// -----------------------------------------------------------------------------
struct ServerInfo {
    std::string name;
    std::string hostname;
    std::string gametype;
    std::string mapname;
    std::string endpoint; // IP:port
    uint32 players = 0;
    uint32 max_players = 0;
    uint32 ping = 0;
    bool passworded = false;
    std::string version;
    std::string tags; // Comma-separated
    int64 last_seen = 0;
};

struct ServerFilter {
    std::string query; // Text search
    std::string gametype;
    std::string region;
    uint32 min_players = 0;
    uint32 max_players = 0;
    bool show_passworded = true;
    bool show_empty = true;
    bool show_full = true;
    int max_ping = 999;
};

using ServerListCallback = std::function<void(const std::vector<ServerInfo>&)>;

class SIXM_SHARED_API ServerBrowser {
    std::string master_server_;
    std::vector<ServerInfo> cached_servers_;
    std::mutex cache_mutex_;

public:
    explicit ServerBrowser(std::string_view master_server = "master.sixm.dev");

    // Fetch server list (async)
    void RefreshAsync(ServerListCallback callback) noexcept;

    // Fetch with filter
    void RefreshAsync(ServerListCallback callback, const ServerFilter& filter) noexcept;

    // Get cached list
    [[nodiscard]] std::vector<ServerInfo> GetCachedServers() const noexcept;

    // Ping server
    [[nodiscard]] Result<uint32> PingServer(std::string_view endpoint) noexcept;

    // Add to favorites
    void AddFavorite(std::string_view endpoint) noexcept;
    void RemoveFavorite(std::string_view endpoint) noexcept;
    [[nodiscard]] std::vector<std::string> GetFavorites() const noexcept;
};

// -----------------------------------------------------------------------------
// Profile Manager (Multiple server/client configurations)
// -----------------------------------------------------------------------------
struct ClientProfile {
    std::string name;
    std::string game_path; // Auto-detected if empty
    std::string server_endpoint;
    std::string player_name;
    std::string player_identifier;
    std::vector<std::string> launch_args;
    bool auto_connect = false;
    bool dev_mode = false;
    std::string custom_resources_path;
};

struct ServerProfile {
    std::string name;
    std::filesystem::path config_path; // server.cfg
    std::filesystem::path resources_path;
    std::filesystem::path database_path;
    std::filesystem::path log_path;
    std::string rcon_password;
    uint16 rcon_port = 30121;
    bool auto_start = false;
    std::vector<std::string> start_args;
};

class SIXM_SHARED_API ProfileManager {
    std::filesystem::path profiles_dir_;
    std::vector<ClientProfile> client_profiles_;
    std::vector<ServerProfile> server_profiles_;

public:
    explicit ProfileManager(std::filesystem::path profiles_dir);

    // Client Profiles
    [[nodiscard]] Result<void> AddClientProfile(const ClientProfile& profile) noexcept;
    [[nodiscard]] Result<void> UpdateClientProfile(std::string_view name, const ClientProfile& profile) noexcept;
    [[nodiscard]] Result<void> RemoveClientProfile(std::string_view name) noexcept;
    [[nodiscard]] const ClientProfile* GetClientProfile(std::string_view name) const noexcept;
    [[nodiscard]] const std::vector<ClientProfile>& GetClientProfiles() const noexcept;

    // Server Profiles
    [[nodiscard]] Result<void> AddServerProfile(const ServerProfile& profile) noexcept;
    [[nodiscard]] Result<void> UpdateServerProfile(std::string_view name, const ServerProfile& profile) noexcept;
    [[nodiscard]] Result<void> RemoveServerProfile(std::string_view name) noexcept;
    [[nodiscard]] const ServerProfile* GetServerProfile(std::string_view name) const noexcept;
    [[nodiscard]] const std::vector<ServerProfile>& GetServerProfiles() const noexcept;

    // Save/Load
    [[nodiscard]] Result<void> Save() noexcept;
    [[nodiscard]] Result<void> Load() noexcept;
};

// -----------------------------------------------------------------------------
// Settings (Persistent Configuration)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API Settings {
    std::filesystem::path config_file_;
    // Using Config from shared

public:
    explicit Settings(std::filesystem::path config_file);

    // Generic get/set
    template<typename T>
    [[nodiscard]] T Get(std::string_view key, T default_value) const noexcept;

    template<typename T>
    void Set(std::string_view key, T value) noexcept;

    // Common settings
    [[nodiscard]] std::string GetGamePath() const noexcept;
    void SetGamePath(std::string_view path) noexcept;

    [[nodiscard]] std::string GetLastServer() const noexcept;
    void SetLastServer(std::string_view endpoint) noexcept;

    [[nodiscard]] std::string GetPlayerName() const noexcept;
    void SetPlayerName(std::string_view name) noexcept;

    [[nodiscard]] bool GetAutoConnect() const noexcept;
    void SetAutoConnect(bool enabled) noexcept;

    [[nodiscard]] bool GetDevMode() const noexcept;
    void SetDevMode(bool enabled) noexcept;

    [[nodiscard]] std::string GetUpdateChannel() const noexcept;
    void SetUpdateChannel(std::string_view channel) noexcept;

    [[nodiscard]] std::string GetLanguage() const noexcept;
    void SetLanguage(std::string_view lang) noexcept;

    // Window settings (GUI)
    [[nodiscard]] int GetWindowX() const noexcept;
    [[nodiscard]] int GetWindowY() const noexcept;
    [[nodiscard]] int GetWindowWidth() const noexcept;
    [[nodiscard]] int GetWindowHeight() const noexcept;
    [[nodiscard]] bool GetWindowMaximized() const noexcept;

    void SetWindowBounds(int x, int y, int w, int h, bool maximized) noexcept;

    // Save
    [[nodiscard]] Result<void> Save() noexcept;
};

// -----------------------------------------------------------------------------
// Crash Reporter
// -----------------------------------------------------------------------------
struct CrashReport {
    std::string crash_id;
    int64 timestamp;
    std::string version;
    std::string platform;
    std::string build_type;
    std::string exception_type;
    std::string exception_message;
    std::string stack_trace;
    std::string minidump_path; // .dmp file
    std::string log_path;
    std::unordered_map<std::string, std::string> metadata;
};

using CrashCallback = std::function<void(const CrashReport&)>;

class SIXM_SHARED_API CrashReporter {
    std::filesystem::path dump_dir_;
    std::filesystem::path log_dir_;
    CrashCallback callback_;
    bool enabled_ = false;

public:
    explicit CrashReporter(std::filesystem::path dump_dir, std::filesystem::path log_dir);

    // Initialize crash handling
    void Initialize() noexcept;

    // Set callback for custom handling
    void SetCallback(CrashCallback cb) noexcept { callback_ = std::move(cb); }

    // Enable/disable
    void SetEnabled(bool enabled) noexcept { enabled_ = enabled; }

    // Manually trigger crash report (for caught exceptions)
    void ReportCrash(std::string_view type, std::string_view message,
                     std::string_view stack_trace) noexcept;

    // Get recent crashes
    [[nodiscard]] std::vector<CrashReport> GetRecentCrashes(size_t limit = 10) const noexcept;

    // Submit to server (optional)
    [[nodiscard]] Result<void> SubmitCrash(const CrashReport& report,
                                            std::string_view api_endpoint) noexcept;
};

// -----------------------------------------------------------------------------
// Main Launcher Application
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LauncherApp {
    std::unique_ptr<GameDetector> game_detector_;
    std::unique_ptr<AutoUpdater> updater_;
    std::unique_ptr<ServerBrowser> browser_;
    std::unique_ptr<ProfileManager> profiles_;
    std::unique_ptr<Settings> settings_;
    std::unique_ptr<CrashReporter> crash_reporter_;

public:
    LauncherApp();
    ~LauncherApp();

    [[nodiscard]] Result<void> Initialize() noexcept;

    // Run GUI (Windows) or CLI (Linux)
    int Run(int argc, char* argv[]) noexcept;

    // Subsystem access
    [[nodiscard]] GameDetector& GetGameDetector() noexcept { return *game_detector_; }
    [[nodiscard]] AutoUpdater& GetUpdater() noexcept { return *updater_; }
    [[nodiscard]] ServerBrowser& GetBrowser() noexcept { return *browser_; }
    [[nodiscard]] ProfileManager& GetProfiles() noexcept { return *profiles_; }
    [[nodiscard]] Settings& GetSettings() noexcept { return *settings_; }
    [[nodiscard]] CrashReporter& GetCrashReporter() noexcept { return *crash_reporter_; }
};

// -----------------------------------------------------------------------------
// Entry Points
// -----------------------------------------------------------------------------
int LauncherMain(int argc, char* argv[]) noexcept;

} // namespace sixm::launcher