#include <sixm/networking/network_manager.hpp>
#include <sixm/networking/packet.hpp>
#include <sixm/networking/connection.hpp>
#include <sixm/networking/channel.hpp>
#include <enet/enet.h>
#include <mutex>
#include <thread>

namespace sixm::networking {

// -----------------------------------------------------------------------------
// NetworkManager Implementation
// -----------------------------------------------------------------------------
NetworkManager::NetworkManager(const Config& config) : config_(config) {
    if (enet_initialize() != 0) {
        throw std::runtime_error("Failed to initialize ENet");
    }
}

NetworkManager::~NetworkManager() {
    Stop();
    enet_deinitialize();
}

Result<void> NetworkManager::StartClient(std::string_view address, uint16 port) {
    std::lock_guard lock(mutex_);
    if (running_) return ErrorCode::AlreadyExists;

    ENetAddress addr;
    enet_address_set_host(&addr, address.data());
    addr.port = port;

    client_host_ = enet_host_create(nullptr, 1, 2, 0, 0);
    if (!client_host_) return ErrorCode::NetworkError;

    client_host_->checksum = enet_crc32;
    enet_host_compress_with_range_coder(client_host_);

    ENetPeer* peer = enet_host_connect(client_host_, &addr, 2, 0);
    if (!peer) return ErrorCode::NetworkError;

    running_ = true;
    is_server_ = false;
    network_thread_ = std::thread(&NetworkManager::RunLoop, this);

    return Success();
}

Result<void> NetworkManager::StartServer(uint16 port, uint32 max_clients) {
    std::lock_guard lock(mutex_);
    if (running_) return ErrorCode::AlreadyExists;

    ENetAddress addr;
    addr.host = ENET_HOST_ANY;
    addr.port = port;

    server_host_ = enet_host_create(&addr, max_clients, 2, 0, 0);
    if (!server_host_) return ErrorCode::NetworkError;

    server_host_->checksum = enet_crc32;
    enet_host_compress_with_range_coder(server_host_);

    running_ = true;
    is_server_ = true;
    network_thread_ = std::thread(&NetworkManager::RunLoop, this);

    return Success();
}

void NetworkManager::Stop() {
    {
        std::lock_guard lock(mutex_);
        running_ = false;
    }

    if (network_thread_.joinable()) {
        network_thread_.join();
    }

    if (client_host_) {
        enet_host_destroy(client_host_);
        client_host_ = nullptr;
    }

    if (server_host_) {
        enet_host_destroy(server_host_);
        server_host_ = nullptr;
    }

    {
        std::lock_guard lock(mutex_);
        connections_.clear();
    }
}

void NetworkManager::RunLoop() {
    ENetEvent event;
    while (running_) {
        ENetHost* host = is_server_ ? server_host_ : client_host_;
        if (!host) break;

        int result = enet_host_service(host, &event, 16); // ~60 FPS
        if (result > 0) {
            HandleEvent(event);
        } else if (result < 0) {
            break;
        }

        // Tick connections
        TickConnections();
    }
}

void NetworkManager::HandleEvent(const ENetEvent& event) {
    switch (event.type) {
        case ENET_EVENT_TYPE_CONNECT: {
            auto conn = std::make_unique<Connection>(event.peer);
            Connection* raw = conn.get();
            {
                std::lock_guard lock(mutex_);
                connections_[event.peer->incomingPeerID] = std::move(conn);
            }
            if (on_connect_) on_connect_(raw);
            break;
        }
        case ENET_EVENT_TYPE_DISCONNECT: {
            Connection* conn = nullptr;
            {
                std::lock_guard lock(mutex_);
                auto it = connections_.find(event.peer->incomingPeerID);
                if (it != connections_.end()) {
                    conn = it->second.get();
                    if (on_disconnect_) on_disconnect_(conn, "Disconnected");
                    connections_.erase(it);
                }
            }
            break;
        }
        case ENET_EVENT_TYPE_RECEIVE: {
            Connection* conn = nullptr;
            {
                std::lock_guard lock(mutex_);
                auto it = connections_.find(event.peer->incomingPeerID);
                if (it != connections_.end()) {
                    conn = it->second.get();
                }
            }
            if (conn) {
                Packet packet(event.packet);
                conn->HandlePacket(packet);
            }
            enet_packet_destroy(event.packet);
            break;
        }
        case ENET_EVENT_TYPE_NONE:
            break;
    }
}

void NetworkManager::TickConnections() {
    std::lock_guard lock(mutex_);
    for (auto& [id, conn] : connections_) {
        conn->Tick();
    }
}

Result<void> NetworkManager::Send(Packet&& packet, uint32 peer_id, uint8 channel, bool reliable) {
    std::lock_guard lock(mutex_);
    ENetHost* host = is_server_ ? server_host_ : client_host_;
    if (!host) return ErrorCode::NetworkError;

    ENetPeer* peer = nullptr;
    if (is_server_) {
        // Find peer by ID
        // In production, maintain peer_id -> ENetPeer mapping
    } else {
        peer = client_host_->peers; // First peer for client
    }

    if (!peer) return ErrorCode::NotFound;

    ENetPacket* enet_packet = enet_packet_create(
        packet.Data(), packet.Size(),
        reliable ? ENET_PACKET_FLAG_RELIABLE : 0
    );

    return enet_peer_send(peer, channel, enet_packet) == 0 ? Success() : ErrorCode::NetworkError;
}

void NetworkManager::Broadcast(Packet&& packet, uint8 channel, bool reliable) {
    if (!is_server_ || !server_host_) return;

    ENetPacket* enet_packet = enet_packet_create(
        packet.Data(), packet.Size(),
        reliable ? ENET_PACKET_FLAG_RELIABLE : 0
    );

    enet_host_broadcast(server_host_, channel, enet_packet);
}

void NetworkManager::SetOnConnect(ConnectCallback cb) noexcept { on_connect_ = std::move(cb); }
void NetworkManager::SetOnDisconnect(DisconnectCallback cb) noexcept { on_disconnect_ = std::move(cb); }
void NetworkManager::SetOnPacket(PacketCallback cb) noexcept { on_packet_ = std::move(cb); }

} // namespace sixm::networking