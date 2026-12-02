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
#include <chrono>

namespace sixm::security {

// -----------------------------------------------------------------------------
// Anti-Cheat System
// Multi-layered: Heuristic, Signature, Behavioral, Kernel (optional)
// -----------------------------------------------------------------------------

enum class DetectionType : uint8 {
    None            = 0,
    MemoryScan      = 1,  // Known cheat signatures in memory
    IntegrityCheck  = 2,  // Game code/data integrity
    Heuristic       = 3,  // Behavioral anomalies
    NetworkAnomaly  = 4,  // Impossible network packets
    ScriptViolation = 5,  // Lua/JS sandbox escape
    SpeedHack       = 6,  // Time manipulation
    Teleport        = 7,  // Impossible movement
    AimBot          = 8,  // Impossible aim
    WallHack        = 9,  // ESP/Wallhack
    Injection       = 10, // DLL/Code injection
    HookDetection   = 11, // API hooks
    DebuggerPresent = 12, // Debugger attached
    VirtualMachine  = 13, // Running in VM
    Custom          = 100, // Custom detection
};

enum class ActionType : uint8 {
    None       = 0,
    Log        = 1,   // Log only
    Warn       = 2,   // Warn player
    Kick       = 3,   // Kick from server
    Ban        = 4,   // Temporary ban
    PermBan    = 5,   // Permanent ban
    ShadowBan  = 6,   // Shadow ban (isolate)
    Screenshot = 7,   // Request screenshot
    Flag       = 8,   // Flag for review
};

struct DetectionEvent {
    DetectionType type;
    ActionType action;
    std::string details;
    std::string evidence; // Base64 encoded
    int64 timestamp;
    PlayerHandle player;
    uint32 confidence; // 0-100
};

using DetectionCallback = std::function<void(const DetectionEvent&)>;

// -----------------------------------------------------------------------------
// Memory Scanner
// -----------------------------------------------------------------------------
class SIXM_SHARED_API MemoryScanner {
    struct Signature {
        std::string name;
        std::vector<uint8> pattern;
        std::string mask; // 'x' = exact, '?' = wildcard
        DetectionType type;
        uint32 confidence;
    };

    std::vector<Signature> signatures_;
    std::mutex mutex_;

public:
    // Add signature (pattern + mask, e.g., "48 8B 05 ?? ?? ?? ??" + "xx????")
    void AddSignature(std::string_view name, std::string_view pattern,
                      std::string_view mask, DetectionType type, uint32 confidence = 80);

    // Load from file (YARA-like format)
    [[nodiscard]] Result<void> LoadSignatures(std::string_view path);

    // Scan memory region
    [[nodiscard]] std::vector<DetectionEvent> ScanRegion(void* base, size_t size,
                                                          PlayerHandle player) noexcept;

    // Scan process memory (requires permissions)
    [[nodiscard]] std::vector<DetectionEvent> ScanProcess(PlayerHandle player) noexcept;

    // Get all signatures
    [[nodiscard]] const std::vector<Signature>& GetSignatures() const noexcept { return signatures_; }
};

// -----------------------------------------------------------------------------
// Integrity Checker
// -----------------------------------------------------------------------------
class SIXM_SHARED_API IntegrityChecker {
    struct CheckRegion {
        void* base;
        size_t size;
        std::vector<uint8> original_hash; // SHA-256
        std::string name;
    };

    std::vector<CheckRegion> regions_;
    std::mutex mutex_;

public:
    // Register critical game region for integrity monitoring
    void RegisterRegion(std::string_view name, void* base, size_t size);

    // Check all registered regions
    [[nodiscard]] std::vector<DetectionEvent> CheckAll(PlayerHandle player) noexcept;

    // Check specific region
    [[nodiscard]] Result<void> CheckRegion(std::string_view name, PlayerHandle player) noexcept;

    // Update baseline (after legitimate game update)
    void UpdateBaseline(std::string_view name) noexcept;
};

// -----------------------------------------------------------------------------
// Heuristic Detector (Behavioral Analysis)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API HeuristicDetector {
    struct PlayerStats {
        PlayerHandle player;
        Vector3 last_pos;
        int64 last_pos_time;
        float max_speed = 0;
        int impossible_moves = 0;
        int aim_snaps = 0;
        int wall_bangs = 0;
        std::vector<float> packet_times;
        std::mutex mutex;
    };

    std::unordered_map<PlayerHandle, PlayerStats> stats_;
    std::mutex mutex_;

    // Thresholds (configurable)
    float max_speed_threshold_ = 100.0f;     // m/s
    float teleport_threshold_ = 50.0f;       // meters per tick
    int max_aim_snaps_per_minute_ = 10;
    int max_wall_bangs_per_minute_ = 5;
    float min_packet_interval_ms_ = 10.0f;   // Rate limit

public:
    // Update player position (called every tick)
    void UpdatePosition(PlayerHandle player, const Vector3& pos, int64 timestamp) noexcept;

    // Report weapon fire (for aimbot/wallhack detection)
    void ReportWeaponFire(PlayerHandle player, const Vector3& origin,
                           const Vector3& target, bool hit) noexcept;

    // Report network packet timing
    void ReportPacket(PlayerHandle player, int64 timestamp) noexcept;

    // Run heuristic checks
    [[nodiscard]] std::vector<DetectionEvent> CheckPlayer(PlayerHandle player) noexcept;

    // Check all players
    [[nodiscard]] std::vector<DetectionEvent> CheckAll() noexcept;

    // Configure thresholds
    void SetMaxSpeed(float speed) noexcept { max_speed_threshold_ = speed; }
    void SetTeleportThreshold(float dist) noexcept { teleport_threshold_ = dist; }
    void SetAimSnapLimit(int limit) noexcept { max_aim_snaps_per_minute_ = limit; }
    void SetWallBangLimit(int limit) noexcept { max_wall_bangs_per_minute_ = limit; }
};

// -----------------------------------------------------------------------------
// Network Anomaly Detector
// -----------------------------------------------------------------------------
class SIXM_SHARED_API NetworkAnomalyDetector {
    struct PacketStats {
        uint32 packets_received = 0;
        uint32 packets_invalid = 0;
        uint32 bytes_received = 0;
        int64 last_packet_time = 0;
        std::unordered_map<uint16, uint32> msg_type_counts;
    };

    std::unordered_map<PlayerHandle, PacketStats> stats_;
    std::mutex mutex_;

public:
    // Process incoming packet
    void ProcessPacket(PlayerHandle player, uint16 msg_type, size_t size,
                        bool valid) noexcept;

    // Check for anomalies
    [[nodiscard]] std::vector<DetectionEvent> CheckPlayer(PlayerHandle player) noexcept;
    [[nodiscard]] std::vector<DetectionEvent> CheckAll() noexcept;

    // Get stats
    [[nodiscard]] PacketStats GetStats(PlayerHandle player) const noexcept;
};

// -----------------------------------------------------------------------------
// Sandbox Violation Detector (Lua/JS)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API SandboxViolationDetector {
    struct Violation {
        std::string api_name;
        std::string resource_name;
        std::string stack_trace;
        int64 timestamp;
    };

    std::vector<Violation> violations_;
    std::mutex mutex_;

public:
    // Report sandbox escape attempt
    void ReportViolation(std::string_view api, std::string_view resource,
                          std::string_view stack) noexcept;

    // Check violations
    [[nodiscard]] std::vector<DetectionEvent> CheckResource(std::string_view resource) noexcept;
    [[nodiscard]] std::vector<DetectionEvent> CheckAll() noexcept;

    // Clear old violations
    void ClearOld(int64 max_age_ms) noexcept;
};

// -----------------------------------------------------------------------------
// Anti-Cheat Manager (Coordinates All Detectors)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API AntiCheatManager {
    MemoryScanner memory_scanner_;
    IntegrityChecker integrity_checker_;
    HeuristicDetector heuristic_detector_;
    NetworkAnomalyDetector network_detector_;
    SandboxViolationDetector sandbox_detector_;

    DetectionCallback on_detection_;
    std::atomic<bool> running_ = false;
    std::thread scan_thread_;
    int64 scan_interval_ms_ = 5000;

    std::unordered_map<PlayerHandle, uint32> detection_scores_; // Accumulated confidence
    std::mutex scores_mutex_;

public:
    AntiCheatManager() = default;
    ~AntiCheatManager();

    // Start/Stop background scanning
    void Start() noexcept;
    void Stop() noexcept;

    // Set detection callback
    void SetOnDetection(DetectionCallback cb) noexcept { on_detection_ = std::move(cb); }

    // Manual scan
    [[nodiscard]] std::vector<DetectionEvent> ScanPlayer(PlayerHandle player) noexcept;
    [[nodiscard]] std::vector<DetectionEvent> ScanAll() noexcept;

    // Report events from other systems
    void ReportPosition(PlayerHandle player, const Vector3& pos, int64 timestamp) noexcept;
    void ReportWeaponFire(PlayerHandle player, const Vector3& origin,
                           const Vector3& target, bool hit) noexcept;
    void ReportPacket(PlayerHandle player, uint16 msg_type, size_t size, bool valid) noexcept;
    void ReportSandboxViolation(std::string_view api, std::string_view resource,
                                 std::string_view stack) noexcept;

    // Player management
    void OnPlayerJoin(PlayerHandle player) noexcept;
    void OnPlayerLeave(PlayerHandle player) noexcept;

    // Configuration
    void SetScanInterval(int64 ms) noexcept { scan_interval_ms_ = ms; }
    void SetActionThreshold(DetectionType type, uint32 confidence, ActionType action) noexcept;

    // Bans
    void BanPlayer(PlayerHandle player, std::string_view reason, int64 duration_ms = -1) noexcept;
    void UnbanPlayer(PlayerHandle player) noexcept;
    [[nodiscard]] bool IsBanned(PlayerHandle player) const noexcept;

    // Whitelist (admins, developers)
    void WhitelistPlayer(PlayerHandle player) noexcept;
    void RemoveWhitelist(PlayerHandle player) noexcept;
    [[nodiscard]] bool IsWhitelisted(PlayerHandle player) const noexcept;

    // Stats
    struct Stats {
        uint64 total_scans = 0;
        uint64 detections = 0;
        uint64 bans = 0;
        uint64 kicks = 0;
        std::unordered_map<DetectionType, uint64> detections_by_type;
    };
    [[nodiscard]] Stats GetStats() const noexcept;
};

// -----------------------------------------------------------------------------
// Global Access
// -----------------------------------------------------------------------------
AntiCheatManager& GetAntiCheatManager() noexcept;

} // namespace sixm::security