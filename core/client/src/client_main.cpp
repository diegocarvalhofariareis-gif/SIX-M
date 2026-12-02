#include <sixm/client/client.hpp>
#include <sixm/client/game_hook.hpp>
#include <sixm/client/renderer.hpp>
#include <sixm/client/input.hpp>
#include <sixm/client/audio.hpp>
#include <sixm/client/nui.hpp>
#include <sixm/client/overlay.hpp>
#include <sixm/client/crash_handler.hpp>
#include <sixm/scripting/lua/lua_runtime.hpp>
#include <sixm/scripting/js/js_runtime.hpp>
#include <sixm/networking/network_manager.hpp>
#include <sixm/networking/onesync.hpp>
#include <sixm/streaming/stream_manager.hpp>
#include <sixm/security/anti_cheat.hpp>
#include <thread>
#include <chrono>

namespace sixm::client {

// -----------------------------------------------------------------------------
// Client Implementation
// -----------------------------------------------------------------------------
struct Client::Impl {
    Config config;
    State state = State::Uninitialized;
    std::unique_ptr<GameHook> game_hook;
    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<Input> input;
    std::unique_ptr<Audio> audio;
    std::unique_ptr<Nui> nui;
    std::unique_ptr<Overlay> overlay;
    std::unique_ptr<CrashHandler> crash_handler;

    std::unique_ptr<scripting::lua::LuaRuntime> lua_runtime;
    std::unique_ptr<scripting::js::JSRuntime> js_runtime;
    std::unique_ptr<networking::NetworkManager> network_manager;
    std::unique_ptr<streaming::StreamingManager> streaming_manager;
    std::unique_ptr<security::AntiCheatManager> anti_cheat;

    // Callbacks
    StateChangeCallback on_state_change;
    ConnectionCallback on_connection_result;
    ChatCallback on_chat_message;
    ConsoleCallback on_console_output;
    CrashCallback on_crash;

    std::thread main_thread;
    std::atomic<bool> running = false;
};

Client::Client(const Config& config) : impl_(std::make_unique<Impl>()) {
    impl_->config = config;
}

Client::~Client() {
    Shutdown();
}

Result<void> Client::Initialize() {
    if (impl_->state != State::Uninitialized) return ErrorCode::AlreadyExists;

    impl_->state = State::Initializing;

    // Set up crash handler
    impl_->crash_handler = std::make_unique<CrashHandler>();
    impl_->crash_handler->Initialize();
    impl_->crash_handler->SetCallback([this](std::string_view dump) {
        if (impl_->on_crash) impl_->on_crash(dump);
    });

    // Initialize game hook
    impl_->game_hook = std::make_unique<GameHook>();
    auto result = impl_->game_hook->Initialize(impl_->config.game_path);
    if (!result) return result;

    // Initialize renderer
    impl_->renderer = std::make_unique<Renderer>();
    result = impl_->renderer->Initialize(impl_->game_hook.get());
    if (!result) return result;

    // Initialize input
    impl_->input = std::make_unique<Input>();
    result = impl_->input->Initialize(impl_->game_hook.get());
    if (!result) return result;

    // Initialize audio
    impl_->audio = std::make_unique<Audio>();
    result = impl_->audio->Initialize();
    if (!result) return result;

    // Initialize NUI
    impl_->nui = std::make_unique<Nui>();
    result = impl_->nui->Initialize(impl_->renderer.get());
    if (!result) return result;

    // Initialize overlay
    impl_->overlay = std::make_unique<Overlay>();
    result = impl_->overlay->Initialize(impl_->renderer.get());
    if (!result) return result;

    // Initialize scripting runtimes
    impl_->lua_runtime = std::make_unique<scripting::lua::LuaRuntime>(scripting::lua::LuaRuntime::Config{
        .max_memory_mb = 64,
        .enable_debug = impl_->config.dev_mode,
        .disabled_libs = {"io", "os", "debug", "package"}
    });

    impl_->js_runtime = std::make_unique<scripting::js::JSRuntime>(scripting::js::JSRuntime::Config{
        .max_memory_mb = 64,
        .enable_bignum = true,
        .enable_typed_arrays = true
    });

    // Initialize networking
    impl_->network_manager = std::make_unique<networking::NetworkManager>(networking::NetworkManager::Config{
        .tick_rate = impl_->config.tick_rate,
        .max_clients = 1
    });

    // Initialize streaming
    impl_->streaming_manager = std::make_unique<streaming::StreamingManager>(nullptr, 1024 * 1024 * 1024); // 1GB cache

    // Initialize anti-cheat
    impl_->anti_cheat = std::make_unique<security::AntiCheatManager>();
    impl_->anti_cheat->SetOnDetection([this](const security::DetectionEvent& event) {
        // Handle detection
    });
    impl_->anti_cheat->Start();

    // Set up network callbacks
    impl_->network_manager->SetOnConnect([this](networking::Connection* conn) {
        impl_->state = State::Connected;
        if (impl_->on_connection_result) impl_->on_connection_result(true, "");
    });

    impl_->network_manager->SetOnDisconnect([this](networking::Connection* conn, std::string_view reason) {
        impl_->state = State::Disconnected;
        if (impl_->on_connection_result) impl_->on_connection_result(false, reason);
    });

    impl_->network_manager->SetOnPacket([this](networking::Connection* conn, const networking::Packet& packet) {
        HandlePacket(packet);
    });

    impl_->state = State::Ready;
    if (impl_->on_state_change) impl_->on_state_change(State::Uninitialized, State::Ready);

    return Success();
}

Result<void> Client::Connect() {
    if (impl_->state != State::Ready) return ErrorCode::InvalidArgument;

    impl_->state = State::Connecting;
    if (impl_->on_state_change) impl_->on_state_change(State::Ready, State::Connecting);

    auto result = impl_->network_manager->StartClient("localhost", 30120);
    if (!result) {
        impl_->state = State::Error;
        if (impl_->on_state_change) impl_->on_state_change(State::Connecting, State::Error);
        if (impl_->on_connection_result) impl_->on_connection_result(false, result.error().ToString());
        return result;
    }

    return Success();
}

void Client::Disconnect(std::string_view reason) {
    if (impl_->state == State::Connected || impl_->state == State::Connecting) {
        impl_->network_manager->Stop();
        impl_->state = State::Disconnected;
        if (impl_->on_state_change) impl_->on_state_change(impl_->state, State::Disconnected);
    }
}

void Client::Shutdown() {
    if (impl_->running) {
        impl_->running = false;
        if (impl_->main_thread.joinable()) impl_->main_thread.join();
    }

    impl_->anti_cheat->Stop();
    impl_->network_manager->Stop();

    impl_->overlay.reset();
    impl_->nui.reset();
    impl_->audio.reset();
    impl_->input.reset();
    impl_->renderer.reset();
    impl_->game_hook.reset();

    impl_->state = State::Uninitialized;
}

void Client::Run() {
    impl_->running = true;
    impl_->main_thread = std::thread([this]() { MainLoop(); });
    impl_->main_thread.join();
}

Result<void> Client::Tick(float delta_time) {
    if (impl_->state != State::Playing) return ErrorCode::InvalidArgument;

    // Tick subsystems
    impl_->input->Tick(delta_time);
    impl_->network_manager->Tick();
    impl_->streaming_manager->Tick(delta_time);
    impl_->anti_cheat->Tick();

    // Tick resources
    // ResourceManager would handle this

    // Render frame
    impl_->renderer->BeginFrame();
    impl_->overlay->Render();
    impl_->nui->Render();
    impl_->renderer->EndFrame();

    return Success();
}

void Client::MainLoop() {
    using namespace std::chrono;
    auto last_time = high_resolution_clock::now();

    while (impl_->running) {
        auto now = high_resolution_clock::now();
        float delta_time = duration<float>(now - last_time).count();
        last_time = now;

        // Cap delta time
        if (delta_time > 0.1f) delta_time = 0.1f;

        // Process window messages
        // ...

        // Tick
        auto result = Tick(delta_time);
        if (!result && impl_->state == State::Error) break;

        // Sleep to maintain tick rate
        auto frame_time = high_resolution_clock::now() - now;
        auto target_frame_time = milliseconds(static_cast<int>(1000.0f / impl_->config.tick_rate));
        if (frame_time < target_frame_time) {
            std::this_thread::sleep_for(target_frame_time - frame_time);
        }
    }
}

Client::State Client::GetState() const noexcept {
    return impl_->state;
}

const Client::Config& Client::GetConfig() const noexcept {
    return impl_->config;
}

void Client::OnStateChange(StateChangeCallback cb) noexcept {
    impl_->on_state_change = std::move(cb);
}

void Client::OnConnectionResult(ConnectionCallback cb) noexcept {
    impl_->on_connection_result = std::move(cb);
}

void Client::OnChatMessage(ChatCallback cb) noexcept {
    impl_->on_chat_message = std::move(cb);
}

void Client::OnConsoleOutput(ConsoleCallback cb) noexcept {
    impl_->on_console_output = std::move(cb);
}

void Client::OnCrash(CrashCallback cb) noexcept {
    impl_->on_crash = std::move(cb);
}

GameHook* Client::GetGameHook() noexcept {
    return impl_->game_hook.get();
}

Renderer* Client::GetRenderer() noexcept {
    return impl_->renderer.get();
}

Input* Client::GetInput() noexcept {
    return impl_->input.get();
}

Audio* Client::GetAudio() noexcept {
    return impl_->audio.get();
}

Nui* Client::GetNui() noexcept {
    return impl_->nui.get();
}

Overlay* Client::GetOverlay() noexcept {
    return impl_->overlay.get();
}

void Client::HandlePacket(const networking::Packet& packet) {
    // Handle incoming packets
    switch (packet.GetMessageType()) {
        case static_cast<uint16>(networking::msg::ConnectionMsg::HelloResponse):
            // Connection accepted
            impl_->state = State::Loading;
            if (impl_->on_state_change) impl_->on_state_change(State::Connecting, State::Loading);
            break;
        case static_cast<uint16>(networking::msg::PlayerMsg::PlayerJoin):
            // Player joined
            break;
        case static_cast<uint16>(networking::msg::ChatMsg::ChatMessage):
            {
                std::string author = packet.ReadString();
                std::string message = packet.ReadString();
                if (impl_->on_chat_message) impl_->on_chat_message(author, message);
            }
            break;
        default:
            break;
    }
}

Result<void> Client::LoadResource(std::string_view name) {
    // Load resource from resources path
    return Success();
}

Result<void> Client::StartResource(std::string_view name) {
    // Start resource
    return Success();
}

Result<void> Client::StopResource(std::string_view name) {
    // Stop resource
    return Success();
}

Result<std::vector<LuaValue>> Client::CallExport(std::string_view resource,
                                                  std::string_view export_name,
                                                  std::vector<LuaValue> args) {
    // Call client export
    return ErrorCode::NotImplemented;
}

void Client::SendChatMessage(std::string_view message) {
    networking::Packet packet(static_cast<uint16>(networking::msg::ChatMsg::ChatMessage));
    packet.WriteString(message);
    impl_->network_manager->Send(std::move(packet), 0, 0, true);
}

void Client::ExecuteCommand(std::string_view command) {
    // Execute console command
}

void Client::PrintToConsole(std::string_view message) {
    if (impl_->on_console_output) impl_->on_console_output(message);
}

void Client::SetCrashHandler() {
    impl_->crash_handler->Initialize();
}

std::string Client::GenerateCrashReport() const {
    return impl_->crash_handler->GenerateReport();
}

// -----------------------------------------------------------------------------
// Global Access
// -----------------------------------------------------------------------------
Client* GetClient() noexcept {
    static Client* instance = nullptr;
    return instance;
}

void SetGlobalClient(std::unique_ptr<Client> client) noexcept {
    GetClient() = client.release();
}

// -----------------------------------------------------------------------------
// Entry Point
// -----------------------------------------------------------------------------
int ClientMain(int argc, char* argv[]) noexcept {
    Client::Config config;

    // Parse command line args
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--server" && i + 1 < argc) {
            config.server_endpoint = argv[++i];
        } else if (arg == "--name" && i + 1 < argc) {
            config.player_name = argv[++i];
        } else if (arg == "--dev") {
            config.dev_mode = true;
        } else if (arg == "--auto-connect") {
            config.auto_connect = true;
        }
    }

    auto client = std::make_unique<Client>(config);
    auto result = client->Initialize();
    if (!result) {
        fprintf(stderr, "Failed to initialize client: %d\n", static_cast<int>(result.error()));
        return 1;
    }

    if (config.auto_connect && !config.server_endpoint.empty()) {
        result = client->Connect();
        if (!result) {
            fprintf(stderr, "Failed to connect: %d\n", static_cast<int>(result.error()));
            return 1;
        }
    }

    SetGlobalClient(std::move(client));
    GetClient()->Run();

    return 0;
}

} // namespace sixm::client