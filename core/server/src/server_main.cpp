#include <sixm/server/server.hpp>
#include <sixm/server/game_loop.hpp>
#include <sixm/server/database.hpp>
#include <sixm/server/admin.hpp>
#include <sixm/server/resource_manager.hpp>
#include <sixm/server/player_manager.hpp>
#include <sixm/server/console.hpp>
#include <sixm/server/rcon.hpp>
#include <sixm/server/metrics.hpp>
#include <sixm/scripting/lua/lua_runtime.hpp>
#include <sixm/scripting/js/js_runtime.hpp>
#include <sixm/networking/network_manager.hpp>
#include <sixm/networking/onesync.hpp>
#include <sixm/security/anti_cheat.hpp>
#include <thread>
#include <chrono>

namespace sixm::server {

// -----------------------------------------------------------------------------
// Server Implementation
// -----------------------------------------------------------------------------
struct Server::Impl {
    Config config;
    State state = State::Stopped;
    std::unique_ptr<GameLoop> game_loop;
    std::unique_ptr<Database> database;
    std::unique_ptr<AdminManager> admin_manager;
    std::unique_ptr<ResourceManager> resource_manager;
    std::unique_ptr<PlayerManager> player_manager;
    std::unique_ptr<Console> console;
    std::unique_ptr<RconServer> rcon_server;
    std::unique_ptr<Metrics> metrics;

    std::unique_ptr<scripting::lua::LuaRuntime> lua_runtime;
    std::unique_ptr<scripting::js::JSRuntime> js_runtime;
    std::unique_ptr<networking::NetworkManager> network_manager;
    std::unique_ptr<security::AntiCheatManager> anti_cheat;

    // Callbacks
    StateChangeCallback on_state_change;
    PlayerConnectCallback on_player_connecting;
    PlayerDisconnectCallback on_player_connected;
    PlayerDisconnectCallback on_player_disconnected;
    ChatCallback on_chat_message;
    CommandCallback on_command;
    ResourceCallback on_resource_start;
    ResourceCallback on_resource_stop;
    ConsoleCallback on_console_output;

    std::thread main_thread;
    std::atomic<bool> running = false;
};

Server::Server(const Config& config) : impl_(std::make_unique<Impl>()) {
    impl_->config = config;
}

Server::~Server() {
    Shutdown();
}

Result<void> Server::Initialize() {
    if (impl_->state != State::Stopped) return ErrorCode::AlreadyExists;

    impl_->state = State::Initializing;

    // Initialize database
    impl_->database = std::make_unique<Database>();
    auto result = impl_->database->Connect(impl_->config.database);
    if (!result) return result;

    // Initialize admin manager
    impl_->admin_manager = std::make_unique<AdminManager>(impl_->database.get());

    // Initialize resource manager
    impl_->resource_manager = std::make_unique<ResourceManager>(impl_->config.resources_path);

    // Initialize player manager
    impl_->player_manager = std::make_unique<PlayerManager>();

    // Initialize console
    impl_->console = std::make_unique<Console>();
    impl_->console->SetCommandHandler([this](std::string_view cmd) {
        ExecuteCommand(cmd);
    });

    // Initialize RCON
    impl_->rcon_server = std::make_unique<RconServer>(impl_->config.rcon_password, impl_->config.rcon_port);
    impl_->rcon_server->SetCommandHandler([this](std::string_view cmd, std::string& output) {
        return ExecuteRconCommand(cmd, output);
    });

    // Initialize metrics
    impl_->metrics = std::make_unique<Metrics>();

    // Initialize scripting runtimes
    impl_->lua_runtime = std::make_unique<scripting::lua::LuaRuntime>(scripting::lua::LuaRuntime::Config{
        .max_memory_mb = 128,
        .enable_debug = impl_->config.dev_mode,
        .disabled_libs = {"io", "os", "debug"}
    });

    impl_->js_runtime = std::make_unique<scripting::js::JSRuntime>(scripting::js::JSRuntime::Config{
        .max_memory_mb = 128,
        .enable_bignum = true,
        .enable_typed_arrays = true
    });

    // Initialize networking
    impl_->network_manager = std::make_unique<networking::NetworkManager>(networking::NetworkManager::Config{
        .tick_rate = impl_->config.tick_rate,
        .max_clients = impl_->config.max_clients
    });

    // Initialize anti-cheat
    impl_->anti_cheat = std::make_unique<security::AntiCheatManager>();
    impl_->anti_cheat->SetOnDetection([this](const security::DetectionEvent& event) {
        HandleDetection(event);
    });
    impl_->anti_cheat->Start();

    // Initialize game loop
    impl_->game_loop = std::make_unique<GameLoop>(impl_->config.tick_rate);

    // Set up network callbacks
    impl_->network_manager->SetOnConnect([this](networking::Connection* conn) {
        HandlePlayerConnect(conn);
    });

    impl_->network_manager->SetOnDisconnect([this](networking::Connection* conn, std::string_view reason) {
        HandlePlayerDisconnect(conn, reason);
    });

    impl_->network_manager->SetOnPacket([this](networking::Connection* conn, const networking::Packet& packet) {
        HandlePacket(conn, packet);
    });

    // Load resources from config
    LoadConfiguredResources();

    impl_->state = State::Stopped;
    return Success();
}

void Server::LoadConfiguredResources() {
    // Parse server.cfg for ensure directives
    // For now, load all resources from resources folder
    auto resources_path = std::filesystem::path(impl_->config.resources_path);
    if (std::filesystem::exists(resources_path)) {
        for (auto& entry : std::filesystem::directory_iterator(resources_path)) {
            if (entry.is_directory()) {
                impl_->resource_manager->LoadResource(entry.path().filename().string());
            }
        }
    }
}

Result<void> Server::Start() {
    if (impl_->state != State::Stopped) return ErrorCode::InvalidArgument;

    impl_->state = State::Starting;
    if (impl_->on_state_change) impl_->on_state_change(State::Stopped, State::Starting);

    // Start network server
    auto result = impl_->network_manager->StartServer(impl_->config.max_clients);
    if (!result) {
        impl_->state = State::Error;
        if (impl_->on_state_change) impl_->on_state_change(State::Starting, State::Error);
        return result;
    }

    // Start RCON
    result = impl_->rcon_server->Start();
    if (!result) return result;

    // Start game loop
    impl_->game_loop->Start([this](float delta_time) {
        Tick(delta_time);
    });

    // Start resource manager
    // Start all configured resources
    // impl_->resource_manager->StartAll();

    // Announce to master server
    if (impl_->config.announce) {
        AnnounceToMasterServer();
    }

    impl_->state = State::Running;
    if (impl_->on_state_change) impl_->on_state_change(State::Starting, State::Running);

    return Success();
}

void Server::Stop(std::string_view reason) {
    if (impl_->state != State::Running) return;

    impl_->state = State::Stopping;
    if (impl_->on_state_change) impl_->on_state_change(State::Running, State::Stopping);

    // Stop game loop
    impl_->game_loop->Stop();

    // Stop all resources
    // impl_->resource_manager->StopAll();

    // Disconnect all players
    // impl_->network_manager->DisconnectAll(reason);

    // Stop RCON
    impl_->rcon_server->Stop();

    // Stop network
    impl_->network_manager->Stop();

    impl_->state = State::Stopped;
    if (impl_->on_state_change) impl_->on_state_change(State::Stopping, State::Stopped);
}

void Server::Shutdown() {
    if (impl_->running) {
        impl_->running = false;
        if (impl_->main_thread.joinable()) impl_->main_thread.join();
    }

    if (impl_->state != State::Stopped) {
        Stop("Server shutting down");
    }

    impl_->anti_cheat->Stop();

    impl_->rcon_server.reset();
    impl_->console.reset();
    impl_->metrics.reset();
    impl_->admin_manager.reset();
    impl_->resource_manager.reset();
    impl_->player_manager.reset();
    impl_->database.reset();

    impl_->state = State::Stopped;
}

void Server::Run() {
    impl_->running = true;
    impl_->main_thread = std::thread([this]() { MainLoop(); });
    impl_->main_thread.join();
}

Result<void> Server::Tick(float delta_time) {
    if (impl_->state != State::Running) return ErrorCode::InvalidArgument;

    // Tick subsystems
    impl_->network_manager->Tick();
    impl_->anti_cheat->Tick();
    impl_->metrics->Tick(delta_time);

    // Tick resources
    // impl_->resource_manager->Tick(delta_time);

    // Update metrics
    // impl_->metrics->Update();

    return Success();
}

void Server::MainLoop() {
    using namespace std::chrono;
    auto last_time = high_resolution_clock::now();

    while (impl_->running) {
        auto now = high_resolution_clock::now();
        float delta_time = duration<float>(now - last_time).count();
        last_time = now;

        if (delta_time > 0.1f) delta_time = 0.1f;

        auto result = Tick(delta_time);
        if (!result && impl_->state == State::Error) break;

        auto frame_time = high_resolution_clock::now() - now;
        auto target_frame_time = milliseconds(static_cast<int>(1000.0f / impl_->config.tick_rate));
        if (frame_time < target_frame_time) {
            std::this_thread::sleep_for(target_frame_time - frame_time);
        }
    }
}

Server::State Server::GetState() const noexcept {
    return impl_->state;
}

const Server::Config& Server::GetConfig() const noexcept {
    return impl_->config;
}

void Server::OnStateChange(StateChangeCallback cb) noexcept {
    impl_->on_state_change = std::move(cb);
}

void Server::OnPlayerConnecting(PlayerConnectCallback cb) noexcept {
    impl_->on_player_connecting = std::move(cb);
}

void Server::OnPlayerConnected(PlayerDisconnectCallback cb) noexcept {
    impl_->on_player_connected = std::move(cb);
}

void Server::OnPlayerDisconnected(PlayerDisconnectCallback cb) noexcept {
    impl_->on_player_disconnected = std::move(cb);
}

void Server::OnChatMessage(ChatCallback cb) noexcept {
    impl_->on_chat_message = std::move(cb);
}

void Server::OnCommand(CommandCallback cb) noexcept {
    impl_->on_command = std::move(cb);
}

void Server::OnResourceStart(ResourceCallback cb) noexcept {
    impl_->on_resource_start = std::move(cb);
}

void Server::OnResourceStop(ResourceCallback cb) noexcept {
    impl_->on_resource_stop = std::move(cb);
}

void Server::OnConsoleOutput(ConsoleCallback cb) noexcept {
    impl_->on_console_output = std::move(cb);
}

GameLoop* Server::GetGameLoop() noexcept {
    return impl_->game_loop.get();
}

Database* Server::GetDatabase() noexcept {
    return impl_->database.get();
}

AdminManager* Server::GetAdmin() noexcept {
    return impl_->admin_manager.get();
}

ResourceManager* Server::GetResourceManager() noexcept {
    return impl_->resource_manager.get();
}

PlayerManager* Server::GetPlayerManager() noexcept {
    return impl_->player_manager.get();
}

Console* Server::GetConsole() noexcept {
    return impl_->console.get();
}

RconServer* Server::GetRcon() noexcept {
    return impl_->rcon_server.get();
}

Metrics* Server::GetMetrics() noexcept {
    return impl_->metrics.get();
}

Result<void> Server::LoadResource(std::string_view name) {
    return impl_->resource_manager->LoadResource(name);
}

Result<void> Server::StartResource(std::string_view name) {
    auto result = impl_->resource_manager->StartResource(name);
    if (result && impl_->on_resource_start) {
        impl_->on_resource_start(name, true);
    }
    return result;
}

Result<void> Server::StopResource(std::string_view name) {
    auto result = impl_->resource_manager->StopResource(name);
    if (result && impl_->on_resource_stop) {
        impl_->on_resource_stop(name, true);
    }
    return result;
}

Result<void> Server::RestartResource(std::string_view name) {
    auto result = impl_->resource_manager->RestartResource(name);
    if (result && impl_->on_resource_start) {
        impl_->on_resource_start(name, true);
    }
    return result;
}

Result<void> Server::EnsureResource(std::string_view name) {
    return impl_->resource_manager->EnsureResource(name);
}

Result<std::vector<LuaValue>> Server::CallExport(std::string_view resource,
                                                  std::string_view export_name,
                                                  std::vector<LuaValue> args) {
    return impl_->resource_manager->CallExport(resource, export_name, args);
}

size_t Server::GetPlayerCount() const noexcept {
    return impl_->player_manager->GetPlayerCount();
}

std::vector<PlayerHandle> Server::GetPlayers() const noexcept {
    return impl_->player_manager->GetAllPlayers();
}

void Server::KickPlayer(PlayerHandle player, std::string_view reason) {
    // Disconnect player
    // impl_->network_manager->DisconnectPlayer(player, reason);
}

void Server::BanPlayer(PlayerHandle player, std::string_view reason, int64 duration_ms) {
    impl_->admin_manager->BanPlayer(player, reason, duration_ms);
}

void Server::UnbanPlayer(std::string_view identifier) {
    impl_->admin_manager->UnbanPlayer(identifier);
}

void Server::SendChatMessage(PlayerHandle player, std::string_view message) {
    // Send chat message to specific player
}

void Server::BroadcastChatMessage(std::string_view message) {
    // Broadcast to all players
    networking::Packet packet(static_cast<uint16>(networking::msg::ChatMsg::ChatMessage));
    packet.WriteString("Server");
    packet.WriteString(message);
    impl_->network_manager->Broadcast(std::move(packet), 0, true);
}

Result<void> Server::ExecuteRconCommand(std::string_view command, std::string& output) {
    // Execute command and capture output
    return impl_->console->Execute(command, output);
}

void Server::ExecuteCommand(std::string_view command) {
    std::string output;
    auto result = ExecuteRconCommand(command, output);
    if (!result) {
        output = "Error: " + std::to_string(static_cast<int>(result.error()));
    }
    if (impl_->on_console_output) impl_->on_console_output(output);
}

void Server::PrintToConsole(std::string_view message) {
    if (impl_->on_console_output) impl_->on_console_output(message);
}

Server::MetricsSnapshot Server::GetMetricsSnapshot() const noexcept {
    return impl_->metrics->GetSnapshot();
}

// -----------------------------------------------------------------------------
// Private Handlers
// -----------------------------------------------------------------------------
void Server::HandlePlayerConnect(networking::Connection* conn) {
    // Create player info
    // Send HelloResponse
    // Trigger OnPlayerConnecting callback
}

void Server::HandlePlayerDisconnect(networking::Connection* conn, std::string_view reason) {
    // Remove player
    // Trigger OnPlayerDisconnected callback
}

void Server::HandlePacket(networking::Connection* conn, const networking::Packet& packet) {
    // Handle different packet types
    switch (packet.GetMessageType()) {
        case static_cast<uint16>(networking::msg::ConnectionMsg::AuthResponse):
            // Handle auth
            break;
        case static_cast<uint16>(networking::msg::PlayerMsg::PlayerJoin):
            // Player fully connected
            if (impl_->on_player_connected) impl_->on_player_connected(conn->GetPlayerHandle(), "");
            break;
        case static_cast<uint16>(networking::msg::ChatMsg::ChatMessage):
            {
                std::string author = packet.ReadString();
                std::string message = packet.ReadString();
                if (impl_->on_chat_message) impl_->on_chat_message(conn->GetPlayerHandle(), message);
            }
            break;
        case static_cast<uint16>(networking::msg::RpcMsg::ClientRpc):
            // Handle client RPC
            break;
        default:
            break;
    }
}

void Server::HandleDetection(const security::DetectionEvent& event) {
    // Apply anti-cheat actions
    switch (event.action) {
        case security::ActionType::Kick:
            KickPlayer(event.player, "Anti-cheat: " + event.details);
            break;
        case security::ActionType::Ban:
            BanPlayer(event.player, "Anti-cheat: " + event.details);
            break;
        case security::ActionType::Flag:
            // Log for review
            PrintToConsole("[ANTICHEAT] " + event.details);
            break;
        default:
            break;
    }
}

void Server::AnnounceToMasterServer() {
    // Send server info to master server
}

} // namespace sixm::server