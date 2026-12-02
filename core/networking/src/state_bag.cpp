#include <sixm/networking/state_bag.hpp>
#include <sixm/protobuf_utils.hpp>
#include <mutex>

namespace sixm::networking {

// -----------------------------------------------------------------------------
// StateBag Implementation
// -----------------------------------------------------------------------------
StateBag::StateBag(StateBagID id, EntityHandle owner, SyncScope scope)
    : id_(id), owner_(owner), scope_(scope) {}

Result<std::vector<uint8>> StateBag::GetRaw(std::string_view key) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = data_.find(key);
    if (it == data_.end()) return ErrorCode::NotFound;
    return it->second;
}

void StateBag::SetRaw(std::string_view key, std::vector<uint8> data, SyncScope scope) noexcept {
    std::lock_guard lock(mutex_);
    data_[std::string(key)] = std::move(data);
    key_scopes_[std::string(key)] = scope;
    ++version_;
    // Call change callback
    auto cb_it = change_callbacks_.find(key);
    if (cb_it != change_callbacks_.end()) {
        cb_it->second(key, data_[key], scope);
    }
}

Result<void> StateBag::SetInt(std::string_view key, int64 value, SyncScope scope) noexcept {
    // Serialize int64
    std::vector<uint8> data(8);
    *reinterpret_cast<int64*>(data.data()) = value;
    SetRaw(key, std::move(data), scope);
    return Success();
}

Result<int64> StateBag::GetInt(std::string_view key) const noexcept {
    auto data = GetRaw(key);
    if (!data || data->size() != 8) return ErrorCode::SerializationError;
    return *reinterpret_cast<const int64*>(data->data());
}

Result<void> StateBag::SetFloat(std::string_view key, double value, SyncScope scope) noexcept {
    std::vector<uint8> data(8);
    *reinterpret_cast<double*>(data.data()) = value;
    SetRaw(key, std::move(data), scope);
    return Success();
}

Result<double> StateBag::GetFloat(std::string_view key) const noexcept {
    auto data = GetRaw(key);
    if (!data || data->size() != 8) return ErrorCode::SerializationError;
    return *reinterpret_cast<const double*>(data->data());
}

Result<void> StateBag::SetString(std::string_view key, std::string_view value, SyncScope scope) noexcept {
    std::vector<uint8> data(value.begin(), value.end());
    SetRaw(key, std::move(data), scope);
    return Success();
}

Result<std::string> StateBag::GetString(std::string_view key) const noexcept {
    auto data = GetRaw(key);
    if (!data) return ErrorCode::NotFound;
    return std::string(reinterpret_cast<const char*>(data->data()), data->size());
}

Result<void> StateBag::SetBool(std::string_view key, bool value, SyncScope scope) noexcept {
    std::vector<uint8> data(1, value ? 1 : 0);
    SetRaw(key, std::move(data), scope);
    return Success();
}

Result<bool> StateBag::GetBool(std::string_view key) const noexcept {
    auto data = GetRaw(key);
    if (!data || data->size() != 1) return ErrorCode::SerializationError;
    return (*data)[0] != 0;
}

Result<void> StateBag::SetVector3(std::string_view key, const Vector3& value, SyncScope scope) noexcept {
    std::vector<uint8> data(12);
    *reinterpret_cast<float*>(data.data()) = value.x;
    *reinterpret_cast<float*>(data.data() + 4) = value.y;
    *reinterpret_cast<float*>(data.data() + 8) = value.z;
    SetRaw(key, std::move(data), scope);
    return Success();
}

Result<Vector3> StateBag::GetVector3(std::string_view key) const noexcept {
    auto data = GetRaw(key);
    if (!data || data->size() != 12) return ErrorCode::SerializationError;
    Vector3 v;
    v.x = *reinterpret_cast<const float*>(data->data());
    v.y = *reinterpret_cast<const float*>(data->data() + 4);
    v.z = *reinterpret_cast<const float*>(data->data() + 8);
    return v;
}

std::vector<std::string> StateBag::GetKeys() const noexcept {
    std::lock_guard lock(mutex_);
    std::vector<std::string> keys;
    keys.reserve(data_.size());
    for (const auto& [key, _] : data_) {
        keys.push_back(key);
    }
    return keys;
}

bool StateBag::HasKey(std::string_view key) const noexcept {
    std::lock_guard lock(mutex_);
    return data_.find(key) != data_.end();
}

void StateBag::DeleteKey(std::string_view key) noexcept {
    std::lock_guard lock(mutex_);
    data_.erase(key);
    key_scopes_.erase(key);
    ++version_;
}

void StateBag::Clear() noexcept {
    std::lock_guard lock(mutex_);
    data_.clear();
    key_scopes_.clear();
    ++version_;
}

std::vector<StateBag::ReplicationData> StateBag::GetReplicationData(uint64 since_version) const noexcept {
    std::lock_guard lock(mutex_);
    std::vector<ReplicationData> result;
    for (const auto& [key, value] : data_) {
        // In production, track per-key version
        if (version_ > since_version) {
            result.push_back({key, value, key_scopes_.at(key), version_});
        }
    }
    return result;
}

void StateBag::ApplyReplication(const std::vector<ReplicationData>& data) noexcept {
    std::lock_guard lock(mutex_);
    for (const auto& item : data) {
        data_[item.key] = item.value;
        key_scopes_[item.key] = item.scope;
    }
    version_ = data.empty() ? version_ : data.back().version;
}

void StateBag::OnChange(std::string_view key, ChangeCallback callback) noexcept {
    std::lock_guard lock(mutex_);
    change_callbacks_[std::string(key)] = std::move(callback);
}

void StateBag::RemoveChangeCallback(std::string_view key) noexcept {
    std::lock_guard lock(mutex_);
    change_callbacks_.erase(key);
}

// -----------------------------------------------------------------------------
// StateBagManager Implementation
// -----------------------------------------------------------------------------
StateBagManager& StateBagManager::Instance() noexcept {
    static StateBagManager instance;
    return instance;
}

StateBag* StateBagManager::CreateForEntity(EntityHandle entity, SyncScope scope) {
    std::lock_guard lock(mutex_);
    auto it = entity_to_bag_.find(entity);
    if (it != entity_to_bag_.end()) {
        return bags_[it->second].get();
    }

    StateBagID id = next_id_++;
    auto bag = std::make_unique<StateBag>(id, entity, scope);
    StateBag* raw = bag.get();
    entity_to_bag_[entity] = id;
    bags_[id] = std::move(bag);
    return raw;
}

StateBag* StateBagManager::GetForEntity(EntityHandle entity) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entity_to_bag_.find(entity);
    return it != entity_to_bag_.end() ? bags_[it->second].get() : nullptr;
}

StateBag* StateBagManager::Get(StateBagID id) noexcept {
    std::lock_guard lock(mutex_);
    auto it = bags_.find(id);
    return it != bags_.end() ? it->second.get() : nullptr;
}

StateBag* StateBagManager::GetGlobal() noexcept {
    static StateBagID global_id = 0;
    std::lock_guard lock(mutex_);
    auto it = bags_.find(global_id);
    if (it == bags_.end()) {
        auto bag = std::make_unique<StateBag>(global_id, 0, SyncScope::Global);
        StateBag* raw = bag.get();
        bags_[global_id] = std::move(bag);
        return raw;
    }
    return it->second.get();
}

void StateBagManager::Remove(StateBagID id) noexcept {
    std::lock_guard lock(mutex_);
    auto it = bags_.find(id);
    if (it != bags_.end()) {
        if (it->second->GetOwner() != 0) {
            entity_to_bag_.erase(it->second->GetOwner());
        }
        bags_.erase(it);
    }
}

void StateBagManager::RemoveForEntity(EntityHandle entity) noexcept {
    std::lock_guard lock(mutex_);
    auto it = entity_to_bag_.find(entity);
    if (it != entity_to_bag_.end()) {
        bags_.erase(it->second);
        entity_to_bag_.erase(it);
    }
}

void StateBagManager::ReplicateToPlayer(PlayerHandle target, uint64 since_version) noexcept {
    // Send state bag updates to specific player
    // Would use NetworkManager
}

void StateBagManager::ReplicateToAll(uint64 since_version) noexcept {
    // Broadcast to all players
}

} // namespace sixm::networking