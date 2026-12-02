#include <sixm/networking/entity_sync.hpp>
#include <sixm/networking/state_bag.hpp>
#include <mutex>
#include <cmath>

namespace sixm::networking {

// -----------------------------------------------------------------------------
// EntitySyncManager Implementation
// -----------------------------------------------------------------------------
Result<EntityHandle> EntitySyncManager::CreateEntity(EntityType type, ModelHash model,
                                                      const Vector3& pos, const Vector3& rot,
                                                      PlayerHandle creator, SyncScope scope) {
    std::lock_guard lock(mutex_);

    EntityHandle handle = next_entity_handle_++;
    EntityEntry entry;
    entry.snapshot.handle = handle;
    entry.snapshot.type = type;
    entry.snapshot.model = model;
    entry.snapshot.position = pos;
    entry.snapshot.rotation = rot;
    entry.snapshot.velocity = {0, 0, 0};
    entry.snapshot.flags = 0;
    entry.snapshot.state_bag = 0;
    entry.snapshot.timestamp = sixm::time::SteadyClock::Now();
    entry.owner = creator;
    entry.sync_scope = scope;
    entry.is_local = false;
    entry.needs_update = true;

    // Create state bag for entity
    auto* bag = StateBagManager::Instance().CreateForEntity(handle, scope);
    entry.snapshot.state_bag = bag->GetId();

    entities_[handle] = std::move(entry);
    player_entities_[creator].push_back(handle);

    return handle;
}

void EntitySyncManager::RemoveEntity(EntityHandle handle) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(handle);
    if (it != entities_.end()) {
        // Remove from player entities
        auto& player_ents = player_entities_[it->second.owner];
        player_ents.erase(
            std::remove(player_ents.begin(), player_ents.end(), handle),
            player_ents.end());

        // Remove state bag
        StateBagManager::Instance().RemoveForEntity(handle);

        entities_.erase(it);
    }
}

EntitySyncManager::EntityEntry* EntitySyncManager::Get(EntityHandle handle) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(handle);
    return it != entities_.end() ? &it->second : nullptr;
}

const EntitySyncManager::EntityEntry* EntitySyncManager::Get(EntityHandle handle) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(handle);
    return it != entities_.end() ? &it->second : nullptr;
}

void EntitySyncManager::UpdateTransform(EntityHandle handle, const Vector3& pos, const Vector3& rot,
                                         const Vector3& vel) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(handle);
    if (it != entities_.end()) {
        it->second.snapshot.position = pos;
        it->second.snapshot.rotation = rot;
        it->second.snapshot.velocity = vel;
        it->second.snapshot.timestamp = sixm::time::SteadyClock::Now();
        it->second.needs_update = true;
    }
}

void EntitySyncManager::SetSyncScope(EntityHandle handle, SyncScope scope) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(handle);
    if (it != entities_.end()) {
        it->second.sync_scope = scope;
        it->second.needs_update = true;
    }
}

void EntitySyncManager::TransferOwnership(EntityHandle handle, PlayerHandle new_owner) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(handle);
    if (it != entities_.end()) {
        PlayerHandle old_owner = it->second.owner;
        it->second.owner = new_owner;
        it->second.needs_update = true;

        // Update player entity lists
        auto& old_ents = player_entities_[old_owner];
        old_ents.erase(
            std::remove(old_ents.begin(), old_ents.end(), handle),
            old_ents.end());
        player_entities_[new_owner].push_back(handle);
    }
}

std::vector<EntityHandle> EntitySyncManager::GetEntitiesInRange(const Vector3& center, float radius,
                                                                 EntityType type) const noexcept {
    std::lock_guard lock(mutex_);
    std::vector<EntityHandle> result;
    float radius_sq = radius * radius;

    for (const auto& [handle, entry] : entities_) {
        if (type != EntityType::Ped && entry.snapshot.type != type) continue;

        float dx = entry.snapshot.position.x - center.x;
        float dy = entry.snapshot.position.y - center.y;
        float dz = entry.snapshot.position.z - center.z;
        float dist_sq = dx*dx + dy*dy + dz*dz;

        if (dist_sq <= radius_sq) {
            result.push_back(handle);
        }
    }
    return result;
}

std::vector<EntitySnapshot> EntitySyncManager::GetVisibleEntities(PlayerHandle player) const noexcept {
    std::lock_guard lock(mutex_);
    std::vector<EntitySnapshot> result;

    // Get player position
    Vector3 player_pos{0, 0, 0};
    // Would get from player manager

    const float VISIBILITY_RADIUS = 500.0f; // 500 meters
    float radius_sq = VISIBILITY_RADIUS * VISIBILITY_RADIUS;

    for (const auto& [handle, entry] : entities_) {
        // Check sync scope
        bool visible = false;
        switch (entry.sync_scope) {
            case SyncScope::Global:
                visible = true;
                break;
            case SyncScope::Proximity: {
                float dx = entry.snapshot.position.x - player_pos.x;
                float dy = entry.snapshot.position.y - player_pos.y;
                float dz = entry.snapshot.position.z - player_pos.z;
                float dist_sq = dx*dx + dy*dy + dz*dz;
                visible = dist_sq <= radius_sq;
                break;
            }
            case SyncScope::Team:
                // Check team membership
                visible = false; // placeholder
                break;
            case SyncScope::Local:
                visible = (entry.owner == player);
                break;
            case SyncScope::ServerOnly:
                visible = false;
                break;
            default:
                visible = false;
        }

        if (visible) {
            result.push_back(entry.snapshot);
        }
    }

    return result;
}

void EntitySyncManager::Tick(float delta_time) noexcept {
    std::lock_guard lock(mutex_);
    for (auto& [handle, entry] : entities_) {
        // Simple physics integration for velocity
        if (entry.snapshot.velocity.x != 0 || entry.snapshot.velocity.y != 0 || entry.snapshot.velocity.z != 0) {
            entry.snapshot.position.x += entry.snapshot.velocity.x * delta_time;
            entry.snapshot.position.y += entry.snapshot.velocity.y * delta_time;
            entry.snapshot.position.z += entry.snapshot.velocity.z * delta_time;
            entry.needs_update = true;
        }
    }
}

std::vector<EntitySnapshot> EntitySyncManager::SerializeChanges(uint64 since_timestamp) const noexcept {
    std::lock_guard lock(mutex_);
    std::vector<EntitySnapshot> result;

    for (const auto& [handle, entry] : entities_) {
        if (entry.snapshot.timestamp > since_timestamp && entry.needs_update) {
            result.push_back(entry.snapshot);
        }
    }

    return result;
}

void EntitySyncManager::ApplySnapshot(const EntitySnapshot& snapshot) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entities_.find(snapshot.handle);
    if (it != entities_.end()) {
        it->second.snapshot = snapshot;
        it->second.needs_update = false;
    } else {
        // Create new entity from snapshot
        EntityEntry entry;
        entry.snapshot = snapshot;
        entry.owner = 0; // Server-owned
        entry.sync_scope = SyncScope::Global;
        entry.is_local = false;
        entry.needs_update = false;
        entities_[snapshot.handle] = std::move(entry);
    }
}

// -----------------------------------------------------------------------------
// PlayerManager Implementation
// -----------------------------------------------------------------------------
PlayerHandle PlayerManager::AddPlayer(std::string_view name, std::string_view identifier,
                                       std::string_view ip, uint16 port) {
    std::lock_guard lock(mutex_);
    PlayerHandle handle = next_handle_++;
    PlayerInfo info;
    info.handle = handle;
    info.name = name;
    info.identifier = identifier;
    info.ip = ip;
    info.port = port;
    info.is_connected = true;
    players_[handle] = std::move(info);
    return handle;
}

void PlayerManager::RemovePlayer(PlayerHandle handle) noexcept {
    std::lock_guard lock(mutex_);
    players_.erase(handle);
}

PlayerManager::PlayerInfo* PlayerManager::Get(PlayerHandle handle) noexcept {
    std::lock_guard lock(mutex_);
    auto it = players_.find(handle);
    return it != players_.end() ? &it->second : nullptr;
}

const PlayerManager::PlayerInfo* PlayerManager::Get(PlayerHandle handle) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = players_.find(handle);
    return it != players_.end() ? &it->second : nullptr;
}

std::vector<PlayerHandle> PlayerManager::GetAllPlayers() const noexcept {
    std::lock_guard lock(mutex_);
    std::vector<PlayerHandle> result;
    result.reserve(players_.size());
    for (const auto& [handle, _] : players_) {
        result.push_back(handle);
    }
    return result;
}

size_t PlayerManager::GetPlayerCount() const noexcept {
    std::lock_guard lock(mutex_);
    return players_.size();
}

void PlayerManager::UpdatePosition(PlayerHandle handle, const Vector3& pos) noexcept {
    std::lock_guard lock(mutex_);
    auto it = players_.find(handle);
    if (it != players_.end()) {
        it->second.position = pos;
    }
}

void PlayerManager::UpdatePing(PlayerHandle handle, float ping) noexcept {
    std::lock_guard lock(mutex_);
    auto it = players_.find(handle);
    if (it != players_.end()) {
        it->second.ping = ping;
    }
}

// -----------------------------------------------------------------------------
// NetIdManager Implementation
// -----------------------------------------------------------------------------
NetID NetIdManager::Register(EntityHandle entity) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entity_to_net_.find(entity);
    if (it != entity_to_net_.end()) return it->second;

    NetID net_id = next_id_++;
    net_to_entity_[net_id] = entity;
    entity_to_net_[entity] = net_id;
    return net_id;
}

void NetIdManager::Unregister(NetID net_id) noexcept {
    std::lock_guard lock(mutex_);
    auto it = net_to_entity_.find(net_id);
    if (it != net_to_entity_.end()) {
        entity_to_net_.erase(it->second);
        net_to_entity_.erase(it);
    }
}

void NetIdManager::UnregisterEntity(EntityHandle entity) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entity_to_net_.find(entity);
    if (it != entity_to_net_.end()) {
        net_to_entity_.erase(it->second);
        entity_to_net_.erase(it);
    }
}

EntityHandle NetIdManager::GetEntity(NetID net_id) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = net_to_entity_.find(net_id);
    return it != net_to_entity_.end() ? it->second : INVALID_ENTITY_HANDLE;
}

NetID NetIdManager::GetNetId(EntityHandle entity) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = entity_to_net_.find(entity);
    return it != entity_to_net_.end() ? it->second : INVALID_NET_ID;
}

bool NetIdManager::IsNetworked(EntityHandle entity) const noexcept {
    std::lock_guard lock(mutex_);
    return entity_to_net_.find(entity) != entity_to_net_.end();
}

} // namespace sixm::networking