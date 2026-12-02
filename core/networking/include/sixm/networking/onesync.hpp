#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <functional>
#include <memory>
#include <mutex>
#include <atomic>

namespace sixm::networking {

// -----------------------------------------------------------------------------
// OneSync v2 - Entity Synchronization & State Bags
// Mirrors FiveM's OneSync but redesigned for GTA VI scale (128+ players)
// -----------------------------------------------------------------------------

// Synchronization Scopes
enum class SyncScope : uint8 {
    None        = 0,    // Not synced
    Local       = 1,    // Only local player
    Proximity   = 2,    // Players in range
    Team        = 3,    // Team members only
    Global      = 4,    // All players
    ServerOnly  = 5,    // Server authoritative
};

// Entity Types (GTA VI expanded)
enum class EntityType : uint8 {
    Ped         = 1,
    Vehicle     = 2,
    Object      = 3,
    Pickup      = 4,
    Blip        = 5,
    Audio       = 6,
    Effect      = 7,
    Rope        = 8,
    Door        = 9,
    Train       = 10,
    Scenario    = 11,
};

// -----------------------------------------------------------------------------
// State Bag (Replicated Key-Value Store)
// Mirrors FiveM's StateBag but with protobuf serialization
// -----------------------------------------------------------------------------
class SIXM_SHARED_API StateBag {
    StateBagID id_;
    EntityHandle owner_; // Entity this bag belongs to (0 = global)
    SyncScope scope_;
    std::unordered_map<std::string, std::vector<uint8>> data_; // Key -> serialized value
    std::unordered_map<std::string, SyncScope> key_scopes_;
    std::mutex mutex_;
    uint64 version_ = 0;

public:
    StateBag(StateBagID id, EntityHandle owner, SyncScope scope = SyncScope::Global);
    ~StateBag() = default;

    // -------------------------------------------------------------------------
    // Access
    // -------------------------------------------------------------------------
    [[nodiscard]] StateBagID GetId() const noexcept { return id_; }
    [[nodiscard]] EntityHandle GetOwner() const noexcept { return owner_; }
    [[nodiscard]] SyncScope GetScope() const noexcept { return scope_; }
    [[nodiscard]] uint64 GetVersion() const noexcept { return version_; }

    // -------------------------------------------------------------------------
    // Generic Set/Get (Protobuf-backed)
    // -------------------------------------------------------------------------
    template<typename T>
    [[nodiscard]] Result<void> Set(std::string_view key, const T& value, SyncScope scope = SyncScope::Global) noexcept {
        static_assert(std::is_base_of_v<google::protobuf::Message, T>, "Value must be a protobuf message");

        std::vector<uint8> buffer;
        if (!value.SerializeToArray(buffer.data(), buffer.size())) {
            return ErrorCode::SerializationError;
        }

        std::lock_guard lock(mutex_);
        data_[std::string(key)] = std::move(buffer);
        key_scopes_[std::string(key)] = scope;
        ++version_;
        return Success();
    }

    template<typename T>
    [[nodiscard]] Result<T> Get(std::string_view key) const noexcept {
        static_assert(std::is_base_of_v<google::protobuf::Message, T>, "Value must be a protobuf message");

        std::lock_guard lock(mutex_);
        auto it = data_.find(key);
        if (it == data_.end()) return ErrorCode::NotFound;

        T value;
        if (!value.ParseFromArray(it->second.data(), it->second.size())) {
            return ErrorCode::SerializationError;
        }
        return value;
    }

    // Raw bytes
    [[nodiscard]] Result<std::vector<uint8>> GetRaw(std::string_view key) const noexcept;
    void SetRaw(std::string_view key, std::vector<uint8> data, SyncScope scope = SyncScope::Global) noexcept;

    // -------------------------------------------------------------------------
    // Convenience Types
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<void> SetInt(std::string_view key, int64 value, SyncScope scope = SyncScope::Global) noexcept;
    [[nodiscard]] Result<int64> GetInt(std::string_view key) const noexcept;

    [[nodiscard]] Result<void> SetFloat(std::string_view key, double value, SyncScope scope = SyncScope::Global) noexcept;
    [[nodiscard]] Result<double> GetFloat(std::string_view key) const noexcept;

    [[nodiscard]] Result<void> SetString(std::string_view key, std::string_view value, SyncScope scope = SyncScope::Global) noexcept;
    [[nodiscard]] Result<std::string> GetString(std::string_view key) const noexcept;

    [[nodiscard]] Result<void> SetBool(std::string_view key, bool value, SyncScope scope = SyncScope::Global) noexcept;
    [[nodiscard]] Result<bool> GetBool(std::string_view key) const noexcept;

    [[nodiscard]] Result<void> SetVector3(std::string_view key, const Vector3& value, SyncScope scope = SyncScope::Global) noexcept;
    [[nodiscard]] Result<Vector3> GetVector3(std::string_view key) const noexcept;

    // -------------------------------------------------------------------------
    // Keys
    // -------------------------------------------------------------------------
    [[nodiscard]] std::vector<std::string> GetKeys() const noexcept;
    [[nodiscard]] bool HasKey(std::string_view key) const noexcept;
    void DeleteKey(std::string_view key) noexcept;
    void Clear() noexcept;

    // -------------------------------------------------------------------------
    // Replication
    // -------------------------------------------------------------------------
    struct ReplicationData {
        std::string key;
        std::vector<uint8> value;
        SyncScope scope;
        uint64 version;
    };

    [[nodiscard]] std::vector<ReplicationData> GetReplicationData(uint64 since_version) const noexcept;
    void ApplyReplication(const std::vector<ReplicationData>& data) noexcept;

    // -------------------------------------------------------------------------
    // Change Callbacks
    // -------------------------------------------------------------------------
    using ChangeCallback = std::function<void(std::string_view, const std::vector<uint8>&, SyncScope)>;
    void OnChange(std::string_view key, ChangeCallback callback) noexcept;
    void RemoveChangeCallback(std::string_view key) noexcept;

private:
    std::unordered_map<std::string, ChangeCallback> change_callbacks_;
};

// -----------------------------------------------------------------------------
// State Bag Manager (Global Registry)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API StateBagManager {
    std::unordered_map<StateBagID, std::unique_ptr<StateBag>> bags_;
    std::unordered_map<EntityHandle, StateBagID> entity_to_bag_;
    std::mutex mutex_;
    StateBagID next_id_ = 1;

public:
    static StateBagManager& Instance() noexcept;

    // Create/Get state bag for entity
    [[nodiscard]] StateBag* CreateForEntity(EntityHandle entity, SyncScope scope = SyncScope::Global);
    [[nodiscard]] StateBag* GetForEntity(EntityHandle entity) noexcept;
    [[nodiscard]] StateBag* Get(StateBagID id) noexcept;

    // Global state bag (no owner)
    [[nodiscard]] StateBag* GetGlobal() noexcept;

    // Remove
    void Remove(StateBagID id) noexcept;
    void RemoveForEntity(EntityHandle entity) noexcept;

    // Iterate
    template<typename F>
    void ForEach(F&& f) noexcept {
        std::lock_guard lock(mutex_);
        for (auto& [id, bag] : bags_) {
            f(*bag);
        }
    }

    // Replication
    void ReplicateToPlayer(PlayerHandle target, uint64 since_version = 0) noexcept;
    void ReplicateToAll(uint64 since_version = 0) noexcept;
};

// -----------------------------------------------------------------------------
// OneSync Entity Manager
// -----------------------------------------------------------------------------
struct EntitySnapshot {
    EntityHandle handle;
    EntityType type;
    ModelHash model;
    Vector3 position;
    Vector3 rotation;
    Vector3 velocity;
    uint32 flags;
    StateBagID state_bag;
    uint64 timestamp;
};

class SIXM_SHARED_API EntitySyncManager {
    struct EntityEntry {
        EntitySnapshot snapshot;
        PlayerHandle owner; // Player who owns/controls this entity
        SyncScope sync_scope;
        bool is_local = false;
        bool needs_update = false;
    };

    std::unordered_map<EntityHandle, EntityEntry> entities_;
    std::unordered_map<PlayerHandle, std::vector<EntityHandle>> player_entities_;
    std::mutex mutex_;

public:
    // Entity creation
    [[nodiscard]] Result<EntityHandle> CreateEntity(EntityType type, ModelHash model,
                                                     const Vector3& pos, const Vector3& rot,
                                                     PlayerHandle creator, SyncScope scope = SyncScope::Proximity);

    // Entity removal
    void RemoveEntity(EntityHandle handle) noexcept;

    // Get entity
    [[nodiscard]] EntityEntry* Get(EntityHandle handle) noexcept;
    [[nodiscard]] const EntityEntry* Get(EntityHandle handle) const noexcept;

    // Update position/rotation (called every tick)
    void UpdateTransform(EntityHandle handle, const Vector3& pos, const Vector3& rot,
                          const Vector3& vel = {}) noexcept;

    // Update sync scope
    void SetSyncScope(EntityHandle handle, SyncScope scope) noexcept;

    // Ownership transfer
    void TransferOwnership(EntityHandle handle, PlayerHandle new_owner) noexcept;

    // Get entities in range (for proximity sync)
    [[nodiscard]] std::vector<EntityHandle> GetEntitiesInRange(const Vector3& center, float radius,
                                                                EntityType type = EntityType::Ped) const noexcept;

    // Get entities for player (what they should see)
    [[nodiscard]] std::vector<EntitySnapshot> GetVisibleEntities(PlayerHandle player) const noexcept;

    // Tick - process updates
    void Tick(float delta_time) noexcept;

    // Serialization for network
    [[nodiscard]] std::vector<EntitySnapshot> SerializeChanges(uint64 since_timestamp) const noexcept;
    void ApplySnapshot(const EntitySnapshot& snapshot) noexcept;
};

// -----------------------------------------------------------------------------
// Player Manager
// -----------------------------------------------------------------------------
struct PlayerInfo {
    PlayerHandle handle;
    std::string name;
    std::string identifier; // Rockstar ID / License
    std::string ip;
    uint16 port;
    bool is_host = false;
    bool is_connected = false;
    Vector3 position;
    int64 last_ping = 0;
    float ping = 0;
};

class SIXM_SHARED_API PlayerManager {
    std::unordered_map<PlayerHandle, PlayerInfo> players_;
    std::mutex mutex_;
    PlayerHandle next_handle_ = 1;

public:
    [[nodiscard]] PlayerHandle AddPlayer(std::string_view name, std::string_view identifier,
                                          std::string_view ip, uint16 port);
    void RemovePlayer(PlayerHandle handle) noexcept;

    [[nodiscard]] PlayerInfo* Get(PlayerHandle handle) noexcept;
    [[nodiscard]] const PlayerInfo* Get(PlayerHandle handle) const noexcept;

    [[nodiscard]] std::vector<PlayerHandle> GetAllPlayers() const noexcept;
    [[nodiscard]] size_t GetPlayerCount() const noexcept;

    void UpdatePosition(PlayerHandle handle, const Vector3& pos) noexcept;
    void UpdatePing(PlayerHandle handle, float ping) noexcept;

    template<typename F>
    void ForEach(F&& f) noexcept {
        std::lock_guard lock(mutex_);
        for (auto& [handle, info] : players_) {
            f(info);
        }
    }
};

// -----------------------------------------------------------------------------
// Network IDs (NetID) - OneSync v2 uses 64-bit
// -----------------------------------------------------------------------------
class SIXM_SHARED_API NetIdManager {
    std::unordered_map<NetID, EntityHandle> net_to_entity_;
    std::unordered_map<EntityHandle, NetID> entity_to_net_;
    std::mutex mutex_;
    NetID next_id_ = 1;

public:
    [[nodiscard]] NetID Register(EntityHandle entity) noexcept;
    void Unregister(NetID net_id) noexcept;
    void UnregisterEntity(EntityHandle entity) noexcept;

    [[nodiscard]] EntityHandle GetEntity(NetID net_id) const noexcept;
    [[nodiscard]] NetID GetNetId(EntityHandle entity) const noexcept;

    // Check if entity is networked
    [[nodiscard]] bool IsNetworked(EntityHandle entity) const noexcept;
};

// -----------------------------------------------------------------------------
// Lua/JS Bindings
// -----------------------------------------------------------------------------
namespace lua_api {
    void RegisterStateBagAPI(scripting::lua::LuaState* L) noexcept;
    void RegisterEntitySyncAPI(scripting::lua::LuaState* L) noexcept;
    void RegisterPlayerAPI(scripting::lua::LuaState* L) noexcept;
}

namespace js_api {
    void RegisterStateBagAPI(scripting::js::JSContext* ctx) noexcept;
    void RegisterEntitySyncAPI(scripting::js::JSContext* ctx) noexcept;
    void RegisterPlayerAPI(scripting::js::JSContext* ctx) noexcept;
}

} // namespace sixm::networking