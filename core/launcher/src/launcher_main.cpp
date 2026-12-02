#include <sixm/launcher/launcher.hpp>
#include <sixm/launcher/game_detector.hpp>
#include <sixm/launcher/auto_updater.hpp>
#include <sixm/launcher/server_browser.hpp>
#include <sixm/launcher/profile_manager.hpp>
#include <sixm/launcher/settings.hpp>
#include <sixm/launcher/crash_reporter.hpp>
#include <sixm/shared.hpp>
#include <sixm/fs.hpp>
#include <thread>
#include <chrono>

namespace sixm::launcher {

// -----------------------------------------------------------------------------
// GameDetector Implementation
// -----------------------------------------------------------------------------
std::vector<GameDetector::GameInstallation> GameDetector::DetectAll() noexcept {
    std::vector<GameInstallation> installations;

    auto steam = DetectSteam();
    if (steam.is_valid) installations.push_back(std::move(steam));

    auto epic = DetectEpic();
    if (epic.is_valid) installations.push_back(std::move(epic));

    auto rockstar = DetectRockstar();
    if (rockstar.is_valid) installations.push_back(std::move(rockstar));

    return installations;
}

GameDetector::GameInstallation GameDetector::DetectSteam() noexcept {
    GameInstallation install;
    install.platform = Platform::Steam;

    // Windows: Check registry for Steam install path
    // HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam -> InstallPath
    // Then check steamapps/common/GTA VI

    // Linux: ~/.steam/steam/steamapps/common/GTA VI

    // For now, return invalid
    install.is_valid = false;
    return install;
}

GameDetector::GameInstallation GameDetector::DetectEpic() noexcept {
    GameInstallation install;
    install.platform = Platform::Epic;

    // Windows: Check registry for Epic Games install path
    // HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\EpicGames\EpicGamesLauncher -> AppDataPath
    // Then check Epic Games/GTAVI

    install.is_valid = false;
    return install;
}

GameDetector::GameInstallation GameDetector::DetectRockstar() noexcept {
    GameInstallation install;
    install.platform = Platform::Rockstar;

    // Windows: Check registry for Rockstar Games Launcher
    // HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Rockstar Games\Rockstar Games Launcher -> InstallPath

    install.is_valid = false;
    return install;
}

bool GameDetector::Validate(const GameInstallation& install) noexcept {
    if (!install.is_valid) return false;
    if (!fs::Exists(install.executable_path.string())) return false;
    return true;
}

std::vector<std::string> GameDetector::GetLaunchArgs(const GameInstallation& install,
                                                      std::string_view server_endpoint) noexcept {
    std::vector<std::string> args;
    // GTA VI launch arguments
    // -scOfflineOnly (for single player)
    // +connect <ip:port> (for FiveM-style connect)
    if (!server_endpoint.empty()) {
        args.push_back("+connect");
        args.push_back(std::string(server_endpoint));
    }
    return args;
}

// -----------------------------------------------------------------------------
// AutoUpdater Implementation
// -----------------------------------------------------------------------------
AutoUpdater::AutoUpdater(std::string_view current_version,
                          std::string_view channel,
                          std::string_view api_endpoint,
                          std::filesystem::path install_path)
    : current_version_(current_version), update_channel_(channel),
      api_endpoint_(api_endpoint), install_path_(install_path) {}

Result<AutoUpdater::UpdateInfo> AutoUpdater::CheckForUpdates() noexcept {
    // HTTP GET to api_endpoint_/updates/check?version=current_version&channel=channel
    // Parse JSON response
    UpdateInfo info;
    info.version = "0.2.0";
    info.channel = update_channel_;
    info.release_notes = "Bug fixes and improvements";
    info.download_url = "https://cdn.sixm.dev/sixm-0.2.0.zip";
    info.sha256 = "abc123...";
    info.size_bytes = 150 * 1024 * 1024;
    info.release_date = sixm::time::RealTimeClock::Now();
    info.mandatory = false;
    return info;
}

Result<void> AutoUpdater::DownloadAndInstall(const UpdateInfo& info, UpdateCallback callback) noexcept {
    UpdateProgress progress;
    progress.stage = UpdateProgress::Stage::Downloading;
    if (callback) callback(progress);

    // Download with progress
    // Verify SHA256
    progress.stage = UpdateProgress::Stage::Verifying;
    if (callback) callback(progress);

    // Extract and install
    progress.stage = UpdateProgress::Stage::Installing;
    if (callback) callback(progress);

    progress.stage = UpdateProgress::Stage::Complete;
    progress.progress = 1.0f;
    if (callback) callback(progress);

    return Success();
}

void AutoUpdater::CheckAsync(UpdateCallback callback) noexcept {
    std::thread([this, callback]() {
        auto info = CheckForUpdates();
        if (info) {
            DownloadAndInstall(*info, callback);
        } else if (callback) {
            UpdateProgress progress;
            progress.stage = UpdateProgress::Stage::Error;
            progress.error_message = info.error().ToString();
            callback(progress);
        }
    }).detach();
}

Result<void> AutoUpdater::Rollback() noexcept {
    // Restore previous version from backup
    return Success();
}

// -----------------------------------------------------------------------------
// ServerBrowser Implementation
// -----------------------------------------------------------------------------
ServerBrowser::ServerBrowser(std::string_view master_server) : master_server_(master_server) {}

void ServerBrowser::RefreshAsync(ServerListCallback callback) noexcept {
    ServerFilter filter;
    RefreshAsync(callback, filter);
}

void ServerBrowser::RefreshAsync(ServerListCallback callback, const ServerFilter& filter) noexcept {
    std::thread([this, callback, filter]() {
        // HTTP GET to master_server_/servers with filter params
        // Parse JSON response
        std::vector<ServerInfo> servers;

        // Mock data for now
        ServerInfo s1;
        s1.name = "SixM Official RP";
        s1.hostname = "rp.sixm.dev";
        s1.gametype = "roleplay";
        s1.mapname = "gta6";
        s1.endpoint = "rp.sixm.dev:30120";
        s1.players = 64;
        s1.max_players = 128;
        s1.ping = 45;
        s1.passworded = false;
        s1.version = "0.1.0";
        s1.tags = "rp,whitelisted,pt-br";
        s1.last_seen = sixm::time::RealTimeClock::Now();
        servers.push_back(s1);

        {
            std::lock_guard lock(cache_mutex_);
            cached_servers_ = servers;
        }

        if (callback) callback(servers);
    }).detach();
}

std::vector<ServerInfo> ServerBrowser::GetCachedServers() const noexcept {
    std::lock_guard lock(cache_mutex_);
    return cached_servers_;
}

Result<uint32_t> ServerBrowser::PingServer(std::string_view endpoint) noexcept {
    // UDP ping to server
    return 50; // ms
}

void ServerBrowser::AddFavorite(std::string_view endpoint) noexcept {
    // Save to favorites file
}

void ServerBrowser::RemoveFavorite(std::string_view endpoint) noexcept {
    // Remove from favorites file
}

std::vector<std::string> ServerBrowser::GetFavorites() const noexcept {
    // Load from favorites file
    return {};
}

// -----------------------------------------------------------------------------
// ProfileManager Implementation
// -----------------------------------------------------------------------------
ProfileManager::ProfileManager(std::filesystem::path profiles_dir) : profiles_dir_(profiles_dir) {
    fs::CreateDirectories(profiles_dir_);
    Load();
}

Result<void> ProfileManager::AddClientProfile(const ClientProfile& profile) noexcept {
    // Check if name exists
    for (const auto& p : client_profiles_) {
        if (p.name == profile.name) return ErrorCode::AlreadyExists;
    }
    client_profiles_.push_back(profile);
    return Save();
}

Result<void> ProfileManager::UpdateClientProfile(std::string_view name, const ClientProfile& profile) noexcept {
    for (auto& p : client_profiles_) {
        if (p.name == name) {
            p = profile;
            return Save();
        }
    }
    return ErrorCode::NotFound;
}

Result<void> ProfileManager::RemoveClientProfile(std::string_view name) noexcept {
    auto it = std::remove_if(client_profiles_.begin(), client_profiles_.end(),
        [name](const ClientProfile& p) { return p.name == name; });
    if (it == client_profiles_.end()) return ErrorCode::NotFound;
    client_profiles_.erase(it, client_profiles_.end());
    return Save();
}

const ProfileManager::ClientProfile* ProfileManager::GetClientProfile(std::string_view name) const noexcept {
    for (const auto& p : client_profiles_) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

const std::vector<ProfileManager::ClientProfile>& ProfileManager::GetClientProfiles() const noexcept {
    return client_profiles_;
}

Result<void> ProfileManager::AddServerProfile(const ServerProfile& profile) noexcept {
    for (const auto& p : server_profiles_) {
        if (p.name == profile.name) return ErrorCode::AlreadyExists;
    }
    server_profiles_.push_back(profile);
    return Save();
}

Result<void> ProfileManager::UpdateServerProfile(std::string_view name, const ServerProfile& profile) noexcept {
    for (auto& p : server_profiles_) {
        if (p.name == name) {
            p = profile;
            return Save();
        }
    }
    return ErrorCode::NotFound;
}

Result<void> ProfileManager::RemoveServerProfile(std::string_view name) noexcept {
    auto it = std::remove_if(server_profiles_.begin(), server_profiles_.end(),
        [name](const ServerProfile& p) { return p.name == name; });
    if (it == server_profiles_.end()) return ErrorCode::NotFound;
    server_profiles_.erase(it, server_profiles_.end());
    return Save();
}

const ProfileManager::ServerProfile* ProfileManager::GetServerProfile(std::string_view name) const noexcept {
    for (const auto& p : server_profiles_) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

const std::vector<ProfileManager::ServerProfile>& ProfileManager::GetServerProfiles() const noexcept {
    return server_profiles_;
}

Result<void> ProfileManager::Save() noexcept {
    // Save to JSON file
    return Success();
}

Result<void> ProfileManager::Load() noexcept {
    // Load from JSON file
    return Success();
}

// -----------------------------------------------------------------------------
// Settings Implementation
// -----------------------------------------------------------------------------
Settings::Settings(std::filesystem::path config_file) : config_file_(config_file) {}

template<typename T>
T Settings::Get(std::string_view key, T default_value) const noexcept {
    // Load from config file (JSON/INI)
    return default_value;
}

template<typename T>
void Settings::Set(std::string_view key, T value) noexcept {
    // Save to config file
}

std::string Settings::GetGamePath() const noexcept {
    return Get("game_path", std::string{});
}

void Settings::SetGamePath(std::string_view path) noexcept {
    Set("game_path", path);
}

std::string Settings::GetLastServer() const noexcept {
    return Get("last_server", std::string{});
}

void Settings::SetLastServer(std::string_view endpoint) noexcept {
    Set("last_server", endpoint);
}

std::string Settings::GetPlayerName() const noexcept {
    return Get("player_name", "Player");
}

void Settings::SetPlayerName(std::string_view name) noexcept {
    Set("player_name", name);
}

bool Settings::GetAutoConnect() const noexcept {
    return Get("auto_connect", false);
}

void Settings::SetAutoConnect(bool enabled) noexcept {
    Set("auto_connect", enabled);
}

bool Settings::GetDevMode() const noexcept {
    return Get("dev_mode", false);
}

void Settings::SetDevMode(bool enabled) noexcept {
    Set("dev_mode", enabled);
}

std::string Settings::GetUpdateChannel() const noexcept {
    return Get("update_channel", "stable");
}

void Settings::SetUpdateChannel(std::string_view channel) noexcept {
    Set("update_channel", channel);
}

std::string Settings::GetLanguage() const noexcept {
    return Get("language", "pt-BR");
}

void Settings::SetLanguage(std::string_view lang) noexcept {
    Set("language", lang);
}

int Settings::GetWindowX() const noexcept {
    return Get("window_x", 100);
}

int Settings::GetWindowY() const noexcept {
    return Get("window_y", 100);
}

int Settings::GetWindowWidth() const noexcept {
    return Get("window_width", 1024);
}

int Settings::GetWindowHeight() const noexcept {
    return Get("window_height", 768);
}

bool Settings::GetWindowMaximized() const noexcept {
    return Get("window_maximized", false);
}

void Settings::SetWindowBounds(int x, int y, int w, int h, bool maximized) noexcept {
    Set("window_x", x);
    Set("window_y", y);
    Set("window_width", w);
    Set("window_height", h);
    Set("window_maximized", maximized);
}

Result<void> Settings::Save() noexcept {
    // Save to file
    return Success();
}

// -----------------------------------------------------------------------------
// CrashReporter Implementation
// -----------------------------------------------------------------------------
CrashReporter::CrashReporter(std::filesystem::path dump_dir, std::filesystem::path log_dir)
    : dump_dir_(dump_dir), log_dir_(log_dir) {
    fs::CreateDirectories(dump_dir_);
    fs::CreateDirectories(log_dir_);
}

void CrashReporter::Initialize() noexcept {
    // Set up crash handler (SetUnhandledExceptionFilter on Windows, signal handlers on Linux)
    enabled_ = true;
}

void CrashReporter::ReportCrash(std::string_view type, std::string_view message,
                                 std::string_view stack_trace) noexcept {
    if (!enabled_) return;

    CrashReport report;
    report.crash_id = sixm::Guid::NewGuid().ToHexString();
    report.timestamp = sixm::time::RealTimeClock::Now();
    report.version = "0.1.0";
    report.platform = "Windows"; // or Linux
    report.build_type = "Release";
    report.exception_type = type;
    report.exception_message = message;
    report.stack_trace = stack_trace;

    // Write minidump
    // Write log

    if (callback_) callback_(report);
}

std::vector<CrashReporter::CrashReport> CrashReporter::GetRecentCrashes(size_t limit) const noexcept {
    // Load from dump_dir_
    return {};
}

Result<void> CrashReporter::SubmitCrash(const CrashReport& report, std::string_view api_endpoint) noexcept {
    // HTTP POST to api_endpoint_/crashes
    return Success();
}

// -----------------------------------------------------------------------------
// LauncherApp Implementation
// -----------------------------------------------------------------------------
LauncherApp::LauncherApp()
    : game_detector_(std::make_unique<GameDetector>()),
      updater_(std::make_unique<AutoUpdater>("0.1.0", "stable", "https://api.sixm.dev", fs::GetSixMRoot())),
      browser_(std::make_unique<ServerBrowser>()),
      profiles_(std::make_unique<ProfileManager>(fs::GetSixMRoot() / "profiles")),
      settings_(std::make_unique<Settings>(fs::GetSixMRoot() / "launcher.cfg")),
      crash_reporter_(std::make_unique<CrashReporter>(fs::GetCrashDumpsPath(), fs::GetLogsPath())) {}

LauncherApp::~LauncherApp() = default;

Result<void> LauncherApp::Initialize() noexcept {
    crash_reporter_->Initialize();

    // Check for updates on startup
    if (settings_->Get("check_updates_on_start", true)) {
        updater_->CheckAsync([this](const AutoUpdater::UpdateProgress& progress) {
            if (progress.stage == AutoUpdater::UpdateProgress::Stage::Complete) {
                // Notify user
            }
        });
    }

    return Success();
}

int LauncherApp::Run(int argc, char* argv[]) noexcept {
    // Parse command line
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--launch-client") {
            // Launch client
        } else if (arg == "--launch-server") {
            // Launch server
        } else if (arg == "--update") {
            // Run update
        }
    }

    // Run GUI message loop (Windows) or CLI loop (Linux)
    // This is platform-specific

    return 0;
}

// -----------------------------------------------------------------------------
// Entry Point
// -----------------------------------------------------------------------------
int LauncherMain(int argc, char* argv[]) noexcept {
    LauncherApp app;
    auto result = app.Initialize();
    if (!result) return 1;
    return app.Run(argc, argv);
}

} // namespace sixm::launcher