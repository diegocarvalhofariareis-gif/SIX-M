#pragma once

// SixM Network Protocol Message IDs
// Compatible with FiveM's message structure but extended for GTA VI

namespace sixm::networking::msg {

// -----------------------------------------------------------------------------
// Connection Management (0x0000 - 0x00FF)
// -----------------------------------------------------------------------------
enum class ConnectionMsg : uint16 {
    // Handshake
    Hello               = 0x0001, // Client -> Server: Version, auth token, capabilities
    HelloResponse       = 0x0002, // Server -> Client: Accept/Reject, session info
    AuthChallenge       = 0x0003, // Server -> Client: Crypto challenge
    AuthResponse        = 0x0004, // Client -> Server: Challenge response
    AuthResult          = 0x0005, // Server -> Client: Success/Failure, player info

    // Session
    SessionStart        = 0x0010, // Server -> Client: Session begun, sync data
    SessionEnd          = 0x0011, // Both: Session ending
    SessionUpdate       = 0x0012, // Server -> Client: Session state change

    // Ping/Pong
    Ping                = 0x0020,
    Pong                = 0x0021,

    // Disconnect
    Disconnect          = 0x0030, // Both: Graceful disconnect with reason
    Kick                = 0x0031, // Server -> Client: Force disconnect
    Ban                 = 0x0032, // Server -> Client: Ban notification
};

// -----------------------------------------------------------------------------
// Player Management (0x0100 - 0x01FF)
// -----------------------------------------------------------------------------
enum class PlayerMsg : uint16 {
    PlayerJoin          = 0x0100, // Server -> All: New player joined
    PlayerLeave         = 0x0101, // Server -> All: Player left
    PlayerInfo          = 0x0102, // Server -> Client: Full player info
    PlayerList          = 0x0103, // Server -> Client: Full player list (on join)
    PlayerUpdate        = 0x0104, // Server -> All: Player state change (name, team, etc.)

    // Voice
    VoiceState          = 0x0110, // Player -> Server/All: Voice activation, volume
    VoiceData           = 0x0111, // Player -> Proximity: Opus audio frames

    // Inventory/Loadout
    LoadoutUpdate       = 0x0120, // Server -> Client: Weapon/ammo changes
    InventoryUpdate     = 0x0121, // Server -> Client: Item changes
};

// -----------------------------------------------------------------------------
// Entity Synchronization (0x0200 - 0x03FF)
// -----------------------------------------------------------------------------
enum class EntityMsg : uint16 {
    // Creation/Deletion
    EntityCreate        = 0x0200, // Server -> Client: Spawn entity
    EntityDelete        = 0x0201, // Server -> Client: Delete entity
    EntityBatchCreate   = 0x0202, // Server -> Client: Multiple entities
    EntityBatchDelete   = 0x0203, // Server -> Client: Multiple deletions

    // State Updates
    EntityPosition      = 0x0210, // Both: Position/rotation update
    EntityVelocity      = 0x0211, // Both: Velocity update
    EntityRotation      = 0x0212, // Both: Rotation update
    EntityFullSync      = 0x0213, // Server -> Client: Complete state
    EntityFlags         = 0x0214, // Both: Flag changes
    EntityModel         = 0x0215, // Server -> Client: Model change

    // Ownership
    EntityOwnerChange   = 0x0220, // Server -> All: Ownership transfer
    EntityOwnerRequest  = 0x0221, // Client -> Server: Request ownership
    EntityOwnerResponse = 0x0222, // Server -> Client: Grant/deny

    // State Bags
    StateBagUpdate      = 0x0230, // Both: Key-value change
    StateBagBatch       = 0x0231, // Both: Multiple keys
    StateBagDelete      = 0x0232, // Both: Key deletion
    StateBagFullSync    = 0x0233, // Server -> Client: Complete bag

    // AI/Behavior
    EntityTask          = 0x0240, // Server -> Client: Task assignment
    EntityCombat        = 0x0241, // Both: Combat state
    EntityAnimation     = 0x0242, // Both: Animation sync
};

// -----------------------------------------------------------------------------
// Vehicle Specific (0x0300 - 0x03FF)
// -----------------------------------------------------------------------------
enum class VehicleMsg : uint16 {
    VehicleCreate       = 0x0300,
    VehicleDelete       = 0x0301,
    VehicleEnter        = 0x0310, // Player entering
    VehicleExit         = 0x0311, // Player exiting
    VehicleSeatChange   = 0x0312,
    VehicleEngine       = 0x0320, // Engine on/off
    VehicleLights       = 0x0321, // Lights state
    VehicleSiren        = 0x0322, // Siren state
    VehicleDoor         = 0x0323, // Door open/close
    VehicleWindow       = 0x0324, // Window up/down
    VehicleTire         = 0x0325, // Tire burst/repair
    VehicleMod          = 0x0330, // Modification changes
    VehicleDamage       = 0x0331, // Damage sync
};

// -----------------------------------------------------------------------------
// RPC / Events (0x0400 - 0x04FF)
// -----------------------------------------------------------------------------
enum class RpcMsg : uint16 {
    // Client -> Server
    ClientRpc           = 0x0400,
    ClientRpcResult     = 0x0401,
    ClientEvent         = 0x0402,

    // Server -> Client
    ServerRpc           = 0x0410,
    ServerRpcResult     = 0x0411,
    ServerEvent         = 0x0412,

    // Broadcast
    BroadcastEvent      = 0x0420,
    BroadcastRpc        = 0x0421,
};

// -----------------------------------------------------------------------------
// Chat / Communication (0x0500 - 0x05FF)
// -----------------------------------------------------------------------------
enum class ChatMsg : uint16 {
    ChatMessage         = 0x0500,
    ChatCommand         = 0x0501,
    ChatSystem          = 0x0502,
    ChatWhisper         = 0x0510,
};

// -----------------------------------------------------------------------------
// Resource Management (0x0600 - 0x06FF)
// -----------------------------------------------------------------------------
enum class ResourceMsg : uint16 {
    ResourceStart       = 0x0600,
    ResourceStop        = 0x0601,
    ResourceRestart     = 0x0602,
    ResourceError       = 0x0603,
    ResourceList        = 0x0610,
    ResourceFile        = 0x0620, // File download
    ResourceFileChunk   = 0x0621,
};

// -----------------------------------------------------------------------------
// Streaming / Assets (0x0700 - 0x07FF)
// -----------------------------------------------------------------------------
enum class StreamingMsg : uint16 {
    AssetRequest        = 0x0700, // Client -> Server: Request asset
    AssetResponse       = 0x0701, // Server -> Client: Asset data
    AssetChunk          = 0x0702, // Streaming chunk
    AssetManifest       = 0x0710, // Manifest sync
    MapData             = 0x0720, // MLO/IPL data
    CollisionData       = 0x0721, // Collision mesh
};

// -----------------------------------------------------------------------------
// Gameplay (0x0800 - 0x08FF)
// -----------------------------------------------------------------------------
enum class GameplayMsg : uint16 {
    // Weapons
    WeaponFire          = 0x0800,
    WeaponImpact        = 0x0801,
    WeaponReload        = 0x0802,
    WeaponAmmo          = 0x0803,

    // Damage
    DamageEvent         = 0x0810,
    DeathEvent          = 0x0811,
    RespawnRequest      = 0x0812,
    RespawnResponse     = 0x0813,

    // Interaction
    Interaction         = 0x0820,
    PickupItem          = 0x0821,
    DropItem            = 0x0822,

    // Vehicles
    VehicleEnterExit    = 0x0830,
    VehicleHijack       = 0x0831,
};

// -----------------------------------------------------------------------------
// Admin / Moderation (0x0900 - 0x09FF)
// -----------------------------------------------------------------------------
enum class AdminMsg : uint16 {
    AdminCommand        = 0x0900,
    AdminAction         = 0x0901,
    PlayerReport        = 0x0910,
    Spectate            = 0x0920,
    Teleport            = 0x0921,
    Freeze              = 0x0922,
    Noclip              = 0x0923,
};

// -----------------------------------------------------------------------------
// Debug / Diagnostics (0x0F00 - 0x0FFF)
// -----------------------------------------------------------------------------
enum class DebugMsg : uint16 {
    DebugPrint          = 0x0F00,
    ProfilerData        = 0x0F10,
    MemoryStats         = 0x0F11,
    NetworkStats        = 0x0F12,
    EntityDebug         = 0x0F20,
};

// -----------------------------------------------------------------------------
// Custom / User Messages (0x8000 - 0xFFFF)
// -----------------------------------------------------------------------------
constexpr uint16 USER_MSG_START = 0x8000;
constexpr uint16 USER_MSG_END   = 0xFFFF;

} // namespace sixm::networking::msg