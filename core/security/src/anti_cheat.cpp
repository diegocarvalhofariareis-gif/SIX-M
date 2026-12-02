#include <sixm/security/anti_cheat.hpp>
#include <sixm/security/sandbox.hpp>
#include <openssl/sha.h>
#include <thread>
#include <chrono>

namespace sixm::security {

// -----------------------------------------------------------------------------
// MemoryScanner Implementation
// -----------------------------------------------------------------------------
void MemoryScanner::AddSignature(std::string_view name, std::string_view pattern,
                                  std::string_view mask, DetectionType type, uint32 confidence) {
    std::lock_guard lock(mutex_);
    Signature sig;
    sig.name = name;
    sig.type = type;
    sig.confidence = confidence;

    // Parse pattern "48 8B 05 ?? ?? ?? ??"
    std::vector<uint8> bytes;
    std::string mask_str;

    size_t pos = 0;
    while (pos < pattern.size()) {
        while (pos < pattern.size() && std::isspace(pattern[pos])) pos++;
        if (pos >= pattern.size()) break;

        if (pattern[pos] == '?') {
            bytes.push_back(0);
            mask_str += '?';
            pos++;
            if (pos < pattern.size() && pattern[pos] == '?') pos++;
        } else {
            char buf[3] = {pattern[pos], pattern[pos+1], 0};
            char* end;
            long val = std::strtol(buf, &end, 16);
            bytes.push_back(static_cast<uint8>(val));
            mask_str += 'x';
            pos += 2;
        }
    }

    sig.pattern = std::move(bytes);
    sig.mask = std::move(mask_str);
    signatures_.push_back(std::move(sig));
}

Result<void> MemoryScanner::LoadSignatures(std::string_view path) {
    // Load from file (YARA-like format)
    // Simplified implementation
    return Success();
}

std::vector<DetectionEvent> MemoryScanner::ScanRegion(void* base, size_t size,
                                                       PlayerHandle player) noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    for (const auto& sig : signatures_) {
        const uint8* data = static_cast<const uint8*>(base);
        const uint8* end = data + size - sig.pattern.size();

        for (const uint8* ptr = data; ptr <= end; ++ptr) {
            bool match = true;
            for (size_t i = 0; i < sig.pattern.size(); ++i) {
                if (sig.mask[i] == 'x' && ptr[i] != sig.pattern[i]) {
                    match = false;
                    break;
                }
            }
            if (match) {
                DetectionEvent event;
                event.type = sig.type;
                event.action = ActionType::Flag;
                event.details = "Memory signature match: " + sig.name;
                event.evidence = "";
                event.timestamp = sixm::time::RealTimeClock::Now();
                event.player = player;
                event.confidence = sig.confidence;
                detections.push_back(event);
            }
        }
    }

    return detections;
}

std::vector<DetectionEvent> MemoryScanner::ScanProcess(PlayerHandle player) noexcept {
    // In production, use platform-specific APIs to scan process memory
    // Windows: ReadProcessMemory, VirtualQueryEx
    // Linux: /proc/pid/mem, ptrace
    return {};
}

// -----------------------------------------------------------------------------
// IntegrityChecker Implementation
// -----------------------------------------------------------------------------
void IntegrityChecker::RegisterRegion(std::string_view name, void* base, size_t size) {
    std::lock_guard lock(mutex_);
    CheckRegion region;
    region.base = base;
    region.size = size;
    region.name = name;
    region.original_hash.resize(SHA256_DIGEST_LENGTH);
    SHA256(static_cast<const uint8*>(base), size, region.original_hash.data());
    regions_.push_back(std::move(region));
}

std::vector<DetectionEvent> IntegrityChecker::CheckAll(PlayerHandle player) noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    for (auto& region : regions_) {
        std::vector<uint8> current_hash(SHA256_DIGEST_LENGTH);
        SHA256(static_cast<const uint8*>(region.base), region.size, current_hash.data());

        if (current_hash != region.original_hash) {
            DetectionEvent event;
            event.type = DetectionType::IntegrityCheck;
            event.action = ActionType::Flag;
            event.details = "Integrity check failed for region: " + region.name;
            event.timestamp = sixm::time::RealTimeClock::Now();
            event.player = player;
            event.confidence = 95;
            detections.push_back(event);
        }
    }

    return detections;
}

Result<void> IntegrityChecker::CheckRegion(std::string_view name, PlayerHandle player) noexcept {
    std::lock_guard lock(mutex_);
    for (auto& region : regions_) {
        if (region.name == name) {
            std::vector<uint8> current_hash(SHA256_DIGEST_LENGTH);
            SHA256(static_cast<const uint8*>(region.base), region.size, current_hash.data());

            if (current_hash != region.original_hash) {
                return ErrorCode::Corrupted;
            }
            return Success();
        }
    }
    return ErrorCode::NotFound;
}

void IntegrityChecker::UpdateBaseline(std::string_view name) noexcept {
    std::lock_guard lock(mutex_);
    for (auto& region : regions_) {
        if (region.name == name) {
            SHA256(static_cast<const uint8*>(region.base), region.size, region.original_hash.data());
            break;
        }
    }
}

// -----------------------------------------------------------------------------
// HeuristicDetector Implementation
// -----------------------------------------------------------------------------
void HeuristicDetector::UpdatePosition(PlayerHandle player, const Vector3& pos, int64 timestamp) noexcept {
    std::lock_guard lock(mutex_);
    auto& stats = stats_[player];

    if (stats.last_pos_time > 0) {
        float dt = (timestamp - stats.last_pos_time) / 1'000'000.0f; // seconds
        if (dt > 0) {
            float dx = pos.x - stats.last_pos.x;
            float dy = pos.y - stats.last_pos.y;
            float dz = pos.z - stats.last_pos.z;
            float dist = std::sqrt(dx*dx + dy*dy + dz*dz);
            float speed = dist / dt;

            if (speed > max_speed_threshold_) {
                stats.max_speed = speed;
                stats.impossible_moves++;
            }

            if (dist > teleport_threshold_) {
                stats.impossible_moves++;
            }
        }
    }

    stats.last_pos = pos;
    stats.last_pos_time = timestamp;
}

void HeuristicDetector::ReportWeaponFire(PlayerHandle player, const Vector3& origin,
                                          const Vector3& target, bool hit) noexcept {
    std::lock_guard lock(mutex_);
    auto& stats = stats_[player];

    // Check for aimbot (instant snap to target)
    // Check for wallhack (shooting through walls)
    // Simplified: just count
    stats.aim_snaps++;
    if (!hit) stats.wall_bangs++;
}

void HeuristicDetector::ReportPacket(PlayerHandle player, int64 timestamp) noexcept {
    std::lock_guard lock(mutex_);
    auto& stats = stats_[player];
    stats.packet_times.push_back(static_cast<float>(timestamp));

    // Keep only last minute
    int64 cutoff = timestamp - 60'000'000;
    stats.packet_times.erase(
        std::remove_if(stats.packet_times.begin(), stats.packet_times.end(),
            [cutoff](float t) { return t < cutoff; }),
        stats.packet_times.end());
}

std::vector<DetectionEvent> HeuristicDetector::CheckPlayer(PlayerHandle player) noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    auto it = stats_.find(player);
    if (it == stats_.end()) return detections;

    const auto& stats = it->second;
    int64 now = sixm::time::RealTimeClock::Now();

    // Speed hack
    if (stats.max_speed > max_speed_threshold_) {
        DetectionEvent event;
        event.type = DetectionType::SpeedHack;
        event.action = ActionType::Flag;
        event.details = "Speed hack detected: " + std::to_string(stats.max_speed) + " m/s";
        event.timestamp = now;
        event.player = player;
        event.confidence = 80;
        detections.push_back(event);
    }

    // Teleport
    if (stats.impossible_moves > 10) {
        DetectionEvent event;
        event.type = DetectionType::Teleport;
        event.action = ActionType::Flag;
        event.details = "Teleport detected: " + std::to_string(stats.impossible_moves) + " impossible moves";
        event.timestamp = now;
        event.player = player;
        event.confidence = 75;
        detections.push_back(event);
    }

    // AimBot
    if (stats.aim_snaps > max_aim_snaps_per_minute_) {
        DetectionEvent event;
        event.type = DetectionType::AimBot;
        event.action = ActionType::Flag;
        event.details = "AimBot detected: " + std::to_string(stats.aim_snaps) + " aim snaps/min";
        event.timestamp = now;
        event.player = player;
        event.confidence = 70;
        detections.push_back(event);
    }

    // WallHack
    if (stats.wall_bangs > max_wall_bangs_per_minute_) {
        DetectionEvent event;
        event.type = DetectionType::WallHack;
        event.action = ActionType::Flag;
        event.details = "WallHack detected: " + std::to_string(stats.wall_bangs) + " wall bangs/min";
        event.timestamp = now;
        event.player = player;
        event.confidence = 65;
        detections.push_back(event);
    }

    // Rate limiting
    if (stats.packet_times.size() > 1000) { // > 1000 packets/min
        DetectionEvent event;
        event.type = DetectionType::NetworkAnomaly;
        event.action = ActionType::Flag;
        event.details = "Packet rate limit exceeded";
        event.timestamp = now;
        event.player = player;
        event.confidence = 85;
        detections.push_back(event);
    }

    return detections;
}

std::vector<DetectionEvent> HeuristicDetector::CheckAll() noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    for (const auto& [player, _] : stats_) {
        auto player_detections = CheckPlayer(player);
        detections.insert(detections.end(), player_detections.begin(), player_detections.end());
    }

    return detections;
}

// -----------------------------------------------------------------------------
// NetworkAnomalyDetector Implementation
// -----------------------------------------------------------------------------
void NetworkAnomalyDetector::ProcessPacket(PlayerHandle player, uint16 msg_type, size_t size, bool valid) noexcept {
    std::lock_guard lock(mutex_);
    auto& stats = stats_[player];
    stats.packets_received++;
    stats.bytes_received += size;
    stats.last_packet_time = sixm::time::RealTimeClock::Now();
    stats.msg_type_counts[msg_type]++;

    if (!valid) {
        stats.packets_invalid++;
    }
}

std::vector<DetectionEvent> NetworkAnomalyDetector::CheckPlayer(PlayerHandle player) noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    auto it = stats_.find(player);
    if (it == stats_.end()) return detections;

    const auto& stats = it->second;

    // High invalid packet rate
    if (stats.packets_received > 100) {
        float invalid_rate = static_cast<float>(stats.packets_invalid) / stats.packets_received;
        if (invalid_rate > 0.1f) { // > 10% invalid
            DetectionEvent event;
            event.type = DetectionType::NetworkAnomaly;
            event.action = ActionType::Flag;
            event.details = "High invalid packet rate: " + std::to_string(invalid_rate * 100) + "%";
            event.timestamp = sixm::time::RealTimeClock::Now();
            event.player = player;
            event.confidence = 80;
            detections.push_back(event);
        }
    }

    return detections;
}

std::vector<DetectionEvent> NetworkAnomalyDetector::CheckAll() noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    for (const auto& [player, _] : stats_) {
        auto player_detections = CheckPlayer(player);
        detections.insert(detections.end(), player_detections.begin(), player_detections.end());
    }

    return detections;
}

NetworkAnomalyDetector::PacketStats NetworkAnomalyDetector::GetStats(PlayerHandle player) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = stats_.find(player);
    return it != stats_.end() ? it->second : PacketStats{};
}

// -----------------------------------------------------------------------------
// SandboxViolationDetector Implementation
// -----------------------------------------------------------------------------
void SandboxViolationDetector::ReportViolation(std::string_view api, std::string_view resource,
                                                std::string_view stack) noexcept {
    std::lock_guard lock(mutex_);
    Violation v;
    v.api_name = api;
    v.resource_name = resource;
    v.stack_trace = stack;
    v.timestamp = sixm::time::RealTimeClock::Now();
    violations_.push_back(std::move(v));
}

std::vector<DetectionEvent> SandboxViolationDetector::CheckResource(std::string_view resource) noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    for (const auto& v : violations_) {
        if (v.resource_name == resource) {
            DetectionEvent event;
            event.type = DetectionType::ScriptViolation;
            event.action = ActionType::Flag;
            event.details = "Sandbox violation: " + v.api_name + " in " + v.resource_name;
            event.evidence = v.stack_trace;
            event.timestamp = v.timestamp;
            event.confidence = 90;
            detections.push_back(event);
        }
    }

    return detections;
}

std::vector<DetectionEvent> SandboxViolationDetector::CheckAll() noexcept {
    std::vector<DetectionEvent> detections;
    std::lock_guard lock(mutex_);

    for (const auto& v : violations_) {
        DetectionEvent event;
        event.type = DetectionType::ScriptViolation;
        event.action = ActionType::Flag;
        event.details = "Sandbox violation: " + v.api_name + " in " + v.resource_name;
        event.evidence = v.stack_trace;
        event.timestamp = v.timestamp;
        event.confidence = 90;
        detections.push_back(event);
    }

    return detections;
}

void SandboxViolationDetector::ClearOld(int64 max_age_ms) noexcept {
    std::lock_guard lock(mutex_);
    int64 cutoff = sixm::time::RealTimeClock::Now() - max_age_ms;
    violations_.erase(
        std::remove_if(violations_.begin(), violations_.end(),
            [cutoff](const Violation& v) { return v.timestamp < cutoff; }),
        violations_.end());
}

// -----------------------------------------------------------------------------
// AntiCheatManager Implementation
// -----------------------------------------------------------------------------
AntiCheatManager::~AntiCheatManager() {
    Stop();
}

void AntiCheatManager::Start() noexcept {
    if (running_.exchange(true)) return;
    scan_thread_ = std::thread([this]() {
        while (running_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(scan_interval_ms_));
            if (running_) {
                auto detections = ScanAll();
                for (auto& det : detections) {
                    if (on_detection_) on_detection_(det);
                    // Apply actions based on thresholds
                }
            }
        }
    });
}

void AntiCheatManager::Stop() noexcept {
    if (!running_.exchange(false)) return;
    if (scan_thread_.joinable()) scan_thread_.join();
}

std::vector<DetectionEvent> AntiCheatManager::ScanPlayer(PlayerHandle player) noexcept {
    std::vector<DetectionEvent> detections;

    auto mem_det = memory_scanner_.ScanProcess(player);
    detections.insert(detections.end(), mem_det.begin(), mem_det.end());

    auto heuristic_det = heuristic_detector_.CheckPlayer(player);
    detections.insert(detections.end(), heuristic_det.begin(), heuristic_det.end());

    auto network_det = network_detector_.CheckPlayer(player);
    detections.insert(detections.end(), network_det.begin(), network_det.end());

    auto sandbox_det = sandbox_detector_.CheckResource(""); // All resources
    detections.insert(detections.end(), sandbox_det.begin(), sandbox_det.end());

    // Accumulate scores
    {
        std::lock_guard lock(scores_mutex_);
        for (auto& det : detections) {
            detection_scores_[player] += det.confidence;
        }
    }

    return detections;
}

std::vector<DetectionEvent> AntiCheatManager::ScanAll() noexcept {
    std::vector<DetectionEvent> detections;

    auto mem_det = memory_scanner_.ScanProcess(0); // All players
    detections.insert(detections.end(), mem_det.begin(), mem_det.end());

    auto heuristic_det = heuristic_detector_.CheckAll();
    detections.insert(detections.end(), heuristic_det.begin(), heuristic_det.end());

    auto network_det = network_detector_.CheckAll();
    detections.insert(detections.end(), network_det.begin(), network_det.end());

    auto sandbox_det = sandbox_detector_.CheckAll();
    detections.insert(detections.end(), sandbox_det.begin(), sandbox_det.end());

    return detections;
}

void AntiCheatManager::ReportPosition(PlayerHandle player, const Vector3& pos, int64 timestamp) noexcept {
    heuristic_detector_.UpdatePosition(player, pos, timestamp);
}

void AntiCheatManager::ReportWeaponFire(PlayerHandle player, const Vector3& origin,
                                         const Vector3& target, bool hit) noexcept {
    heuristic_detector_.ReportWeaponFire(player, origin, target, hit);
}

void AntiCheatManager::ReportPacket(PlayerHandle player, uint16 msg_type, size_t size, bool valid) noexcept {
    network_detector_.ProcessPacket(player, msg_type, size, valid);
}

void AntiCheatManager::ReportSandboxViolation(std::string_view api, std::string_view resource,
                                               std::string_view stack) noexcept {
    sandbox_detector_.ReportViolation(api, resource, stack);
}

void AntiCheatManager::OnPlayerJoin(PlayerHandle player) noexcept {
    std::lock_guard lock(scores_mutex_);
    detection_scores_[player] = 0;
}

void AntiCheatManager::OnPlayerLeave(PlayerHandle player) noexcept {
    std::lock_guard lock(scores_mutex_);
    detection_scores_.erase(player);
}

void AntiCheatManager::SetScanInterval(int64 ms) noexcept {
    scan_interval_ms_ = ms;
}

void AntiCheatManager::SetActionThreshold(DetectionType type, uint32 confidence, ActionType action) noexcept {
    // Store threshold config
}

void AntiCheatManager::BanPlayer(PlayerHandle player, std::string_view reason, int64 duration_ms) noexcept {
    // Implementation would integrate with server ban system
}

void AntiCheatManager::UnbanPlayer(PlayerHandle player) noexcept {
    // Implementation
}

bool AntiCheatManager::IsBanned(PlayerHandle player) const noexcept {
    return false; // placeholder
}

void AntiCheatManager::WhitelistPlayer(PlayerHandle player) noexcept {
    // Implementation
}

void AntiCheatManager::RemoveWhitelist(PlayerHandle player) noexcept {
    // Implementation
}

bool AntiCheatManager::IsWhitelisted(PlayerHandle player) const noexcept {
    return false; // placeholder
}

AntiCheatManager::Stats AntiCheatManager::GetStats() const noexcept {
    Stats stats;
    stats.total_scans = 0;
    stats.detections = 0;
    stats.bans = 0;
    stats.kicks = 0;
    return stats;
}

AntiCheatManager& GetAntiCheatManager() noexcept {
    static AntiCheatManager instance;
    return instance;
}

} // namespace sixm::security