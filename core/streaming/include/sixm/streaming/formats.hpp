#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <memory>
#include <cstdint>
#include <span>

namespace sixm::streaming {

// -----------------------------------------------------------------------------
// GTA VI Asset Format Specifications (RAGE 9)
// Based on reverse engineering / speculation from GTA V formats
// -----------------------------------------------------------------------------

// Magic numbers for GTA VI formats
constexpr uint32 YFT2_MAGIC   = 0x32544659; // 'YFT2'
constexpr uint32 YDR2_MAGIC   = 0x32524459; // 'YDR2'
constexpr uint32 YTD2_MAGIC   = 0x32445459; // 'YTD2'
constexpr uint32 YMT2_MAGIC   = 0x32544D59; // 'YMT2'
constexpr uint32 YMAP2_MAGIC  = 0x3250414D; // 'YMAP2' (was YMAP)
constexpr uint32 YTYP2_MAGIC  = 0x32505459; // 'YTYP2'
constexpr uint32 YNV2_MAGIC   = 0x32564E59; // 'YNV2' (navmesh)
constexpr uint32 YSC2_MAGIC   = 0x32435359; // 'YSC2' (script)
constexpr uint32 RPF2_MAGIC   = 0x32465052; // 'RPF2'
constexpr uint32 SIXM_MAGIC   = 0x4D584953; // 'SIXM'

// -----------------------------------------------------------------------------
// Common Structures
// -----------------------------------------------------------------------------
struct SIXM_SHARED_API RageVector3 {
    float x, y, z;
};

struct SIXM_SHARED_API RageVector4 {
    float x, y, z, w;
};

struct SIXM_SHARED_API RageMatrix4x4 {
    float m[16];
};

struct SIXM_SHARED_API RageQuaternion {
    float x, y, z, w;
};

struct SIXM_SHARED_API AABB {
    RageVector3 min, max;
};

struct SIXM_SHARED_API BoundingSphere {
    RageVector3 center;
    float radius;
};

// -----------------------------------------------------------------------------
// YFT2 - Fragment (Drawable + Physics)
// GTA VI: Enhanced with more LODs, tessellation, cloth, destruction
// -----------------------------------------------------------------------------
namespace yft2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = YFT2_MAGIC;
    uint16 version = VERSION;
    uint16 flags;
    uint32 name_hash;
    uint32 drawable_count;
    uint32 physics_count;
    uint32 lod_count; // GTA VI: more LODs
    AABB aabb;
    BoundingSphere bounds;
    uint64 checksum;
};

struct Drawable {
    uint32 name_hash;
    uint32 shader_group;
    uint32 bone_count;
    uint32 drawable_model_count;
    uint32 lod_count;
    AABB aabb;
    BoundingSphere bounds;
    uint32 flags; // GTA VI: tessellation, ray-tracing, etc.
    // Followed by: shader_mappings, bones, models, lods
};

struct Physics {
    uint32 name_hash;
    uint32 type; // 1=static, 2=dynamic, 3=ragdoll, 4=vehicle, 5=cloth, 6=destruction
    uint32 bone_count;
    uint32 child_count;
    uint32 joint_count;
    uint32 geom_count;
    RageMatrix4x4 transform;
    float mass;
    float inertia[3];
    uint32 flags; // GTA VI: soft-body, fracture, etc.
    // Followed by: bones, children, joints, geometries
};

struct LOD {
    float distance;
    uint32 flags;
    // Per-model LOD data
};

} // namespace yft2

// -----------------------------------------------------------------------------
// YDR2 - Drawable (Mesh + Shaders)
// GTA VI: Nanite-style virtualized geometry, mesh shaders, ray-tracing
// -----------------------------------------------------------------------------
namespace ydr2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = YDR2_MAGIC;
    uint16 version = VERSION;
    uint16 flags;
    uint32 name_hash;
    uint32 shader_group;
    uint32 bone_count;
    uint32 drawable_model_count;
    uint32 lod_count;
    AABB aabb;
    BoundingSphere bounds;
    uint64 checksum;
};

struct ShaderMapping {
    uint32 shader_hash;
    uint32 render_bucket; // opaque, alpha, decal, etc.
    uint32 flags;
};

struct Bone {
    uint32 name_hash;
    uint32 parent_index;
    uint32 flags;
    RageVector3 translation;
    RageQuaternion rotation;
    RageVector3 scale;
    RageMatrix4x4 inverse_bind;
};

struct DrawableModel {
    uint32 name_hash;
    uint32 shader_mapping_index;
    uint32 bone_index_count;
    uint32 vertex_buffer_count;
    uint32 index_buffer_count;
    AABB aabb;
    BoundingSphere bounds;
    uint32 flags; // GTA VI: mesh shader, RTX, virtualized geometry
    // Followed by: bone_indices, vertex_buffers, index_buffers
};

struct VertexBuffer {
    uint32 format_hash; // Position, Normal, Tangent, UV0, UV1, Color, BoneIndices, BoneWeights, etc.
    uint32 stride;
    uint32 count;
    uint32 flags; // GTA VI: compressed, streamed, virtualized
    // Data follows
};

struct IndexBuffer {
    uint32 format; // 16-bit / 32-bit
    uint32 count;
    uint32 flags;
    // Data follows
};

} // namespace ydr2

// -----------------------------------------------------------------------------
// YTD2 - Texture Dictionary
// GTA VI: BC7/ASTC, virtual texturing, mip streaming, ray-tracing textures
// -----------------------------------------------------------------------------
namespace ytd2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = YTD2_MAGIC;
    uint16 version = VERSION;
    uint16 flags;
    uint32 name_hash;
    uint32 texture_count;
    uint64 checksum;
};

struct TextureEntry {
    uint32 name_hash;
    uint32 format; // DXT1, DXT5, BC7, ASTC, RGBA8, etc.
    uint32 width;
    uint32 height;
    uint32 mip_count;
    uint32 flags; // GTA VI: virtual, streamed, RTX, HDR
    uint64 data_offset;
    uint64 data_size;
};

} // namespace ytd2

// -----------------------------------------------------------------------------
// YMT2 - Metadata (Entity Archetypes, etc.)
// -----------------------------------------------------------------------------
namespace ymt2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = YMT2_MAGIC;
    uint16 version = VERSION;
    uint16 flags;
    uint32 name_hash;
    uint32 archetype_count;
    uint64 checksum;
};

struct Archetype {
    uint32 name_hash;
    uint32 type; // ped, vehicle, weapon, scenario, etc.
    uint32 model_hash;
    uint32 lod_count;
    uint32 component_count;
    uint32 flags;
    // Followed by: components, lods, etc.
};

} // namespace ymt2

// -----------------------------------------------------------------------------
// YMAP2 - Map Data (IPL/MLO)
// GTA VI: Streaming sectors, world partitions, LOD streaming
// -----------------------------------------------------------------------------
namespace ymap2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = YMAP2_MAGIC;
    uint16 version = VERSION;
    uint16 flags;
    uint32 name_hash;
    uint32 entity_count;
    uint32 car_generator_count;
    uint32 occlusion_count;
    uint32 physics_dictionary_count;
    uint32 instanced_data_count;
    AABB aabb;
    BoundingSphere bounds;
    uint64 checksum;
};

struct Entity {
    uint32 archetype_hash;
    uint32 flags;
    RageMatrix4x4 transform;
    uint32 lod_dist;
    uint32 child_count;
    // Followed by: children, extensions
};

struct CarGenerator {
    uint32 model_hash;
    RageVector3 position;
    float heading;
    uint32 flags;
    uint32 body_color1;
    uint32 body_color2;
    uint32 livery;
};

struct Occlusion {
    uint32 type; // box, sphere, capsule
    RageMatrix4x4 transform;
    uint32 flags;
};

} // namespace ymap2

// -----------------------------------------------------------------------------
// YTYP2 - Type Dictionary (Archetype Definitions)
// -----------------------------------------------------------------------------
namespace ytyp2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = YTYP2_MAGIC;
    uint16 version = VERSION;
    uint16 flags;
    uint32 name_hash;
    uint32 archetype_count;
    uint64 checksum;
};

} // namespace ytyp2

// -----------------------------------------------------------------------------
// RPF2 - Archive Format (GTA VI)
// GTA VI: Larger files, better compression, encryption, streaming hints
// -----------------------------------------------------------------------------
namespace rpf2 {

constexpr uint16 VERSION = 2;

struct Header {
    uint32 magic = RPF2_MAGIC;
    uint16 version = VERSION;
    uint16 flags; // encrypted, compressed, streaming
    uint32 entry_count;
    uint64 name_table_offset;
    uint64 name_table_size;
    uint64 entry_table_offset;
    uint64 entry_table_size;
    uint64 data_offset;
    uint64 checksum;
};

struct Entry {
    uint32 name_hash;
    uint32 name_offset; // into name table
    uint64 offset; // data offset from data_offset
    uint64 size;   // uncompressed size
    uint64 compressed_size;
    uint32 flags; // compressed, encrypted, streaming, resource
    uint32 type;  // file type hash
    uint64 checksum;
};

struct ResourceEntry : Entry {
    uint32 resource_type; // drawable, texture, clip, etc.
    uint32 streaming_priority;
    uint32 lod_level;
    uint64 virtual_size; // for virtual texturing
};

} // namespace rpf2

// -----------------------------------------------------------------------------
// SIXM Package Format (Custom for SixM Resources)
// Self-contained resource packages with dependencies, metadata, signatures
// -----------------------------------------------------------------------------
namespace sixm {

constexpr uint16 VERSION = 1;

struct Header {
    uint32 magic = SIXM_MAGIC;
    uint16 version = VERSION;
    uint16 flags; // signed, encrypted, compressed
    uint32 resource_name_hash;
    uint64 manifest_offset;
    uint64 manifest_size;
    uint64 file_table_offset;
    uint64 file_table_size;
    uint64 data_offset;
    uint64 total_size;
    uint8 signature[64]; // Ed25519
    uint8 publisher_key[32];
    uint64 timestamp;
    uint64 checksum;
};

struct Manifest {
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::vector<std::string> dependencies; // resource names with version constraints
    std::vector<std::string> client_scripts;
    std::vector<std::string> server_scripts;
    std::vector<std::string> shared_scripts;
    std::vector<std::string> files; // asset files
    std::vector<std::string> exports;
    std::vector<std::string> server_exports;
    std::unordered_map<std::string, std::string> metadata;
};

struct FileEntry {
    uint32 name_hash;
    uint64 offset;
    uint64 size;
    uint64 compressed_size;
    uint32 flags; // compressed, encrypted, streaming, script, asset
    uint32 type_hash; // .lua, .js, .yft2, .ytd2, etc.
    uint64 checksum;
    uint8 sha256[32];
};

} // namespace sixm

// -----------------------------------------------------------------------------
// Asset Loader Interface
// -----------------------------------------------------------------------------
class SIXM_SHARED_API IAssetLoader {
public:
    virtual ~IAssetLoader() = default;

    // Load from file/memory
    [[nodiscard]] virtual Result<std::vector<uint8>> LoadRaw(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::vector<uint8>> LoadRaw(std::span<const uint8> data) = 0;

    // Parse specific formats
    [[nodiscard]] virtual Result<std::unique_ptr<yft2::Header>> ParseYFT2(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::unique_ptr<ydr2::Header>> ParseYDR2(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::unique_ptr<ytd2::Header>> ParseYTD2(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::unique_ptr<ymt2::Header>> ParseYMT2(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::unique_ptr<ymap2::Header>> ParseYMAP2(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::unique_ptr<ytyp2::Header>> ParseYTYP2(std::string_view path) = 0;

    // SixM package
    [[nodiscard]] virtual Result<std::unique_ptr<sixm::Header>> ParseSixMPackage(std::string_view path) = 0;
    [[nodiscard]] virtual Result<sixm::Manifest> ReadManifest(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::vector<sixm::FileEntry>> ListFiles(std::string_view path) = 0;
    [[nodiscard]] virtual Result<std::vector<uint8>> ExtractFile(std::string_view package, std::string_view file) = 0;
};

// -----------------------------------------------------------------------------
// Asset Cache (LRU with streaming priority)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API AssetCache {
    struct CacheEntry {
        AssetHash hash;
        std::vector<uint8> data;
        int64 last_access;
        int64 size;
        uint32 priority; // streaming priority
        bool pinned;
    };

    std::unordered_map<AssetHash, std::unique_ptr<CacheEntry>> entries_;
    std::mutex mutex_;
    int64 max_size_bytes_ = 1024 * 1024 * 1024; // 1GB default
    int64 current_size_ = 0;
    int64 access_counter_ = 0;

public:
    explicit AssetCache(int64 max_size = 1024 * 1024 * 1024) : max_size_bytes_(max_size) {}

    // Get asset (loads if not cached)
    [[nodiscard]] Result<std::vector<uint8>> Get(AssetHash hash, IAssetLoader* loader);

    // Put asset in cache
    void Put(AssetHash hash, std::vector<uint8> data, uint32 priority = 0);

    // Pin/Unpin (keep in cache)
    void Pin(AssetHash hash) noexcept;
    void Unpin(AssetHash hash) noexcept;

    // Remove
    void Remove(AssetHash hash) noexcept;
    void Clear() noexcept;

    // Eviction
    void EvictLRU(int64 target_size) noexcept;
    void SetMaxSize(int64 bytes) noexcept { max_size_bytes_ = bytes; }

    [[nodiscard]] int64 GetCurrentSize() const noexcept { return current_size_; }
    [[nodiscard]] int64 GetMaxSize() const noexcept { return max_size_bytes_; }
    [[nodiscard]] size_t GetEntryCount() const noexcept { return entries_.size(); }

    // Stats
    struct Stats {
        int64 current_size = 0;
        int64 max_size = 0;
        size_t entries = 0;
        size_t hits = 0;
        size_t misses = 0;
        double hit_rate = 0.0;
    };
    [[nodiscard]] Stats GetStats() const noexcept;
};

// -----------------------------------------------------------------------------
// Streaming Manager (Coordinates asset streaming)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API StreamingManager {
    AssetCache cache_;
    IAssetLoader* loader_ = nullptr;
    std::mutex mutex_;

    // Streaming requests
    struct StreamRequest {
        AssetHash hash;
        uint32 priority;
        std::function<void(Result<std::vector<uint8>>)> callback;
        int64 requested_time;
    };
    std::vector<StreamRequest> pending_requests_;

public:
    explicit StreamingManager(IAssetLoader* loader, int64 cache_size = 1024 * 1024 * 1024);

    // Request asset (async)
    void Request(AssetHash hash, uint32 priority,
                 std::function<void(Result<std::vector<uint8>>)> callback);

    // Request asset (sync)
    [[nodiscard]] Result<std::vector<uint8>> RequestSync(AssetHash hash, uint32 priority = 0);

    // Preload (background)
    void Preload(std::span<const AssetHash> hashes, uint32 priority = 0);

    // Cancel request
    void Cancel(AssetHash hash) noexcept;

    // Tick (process streaming)
    void Tick(float delta_time) noexcept;

    // Cache access
    [[nodiscard]] AssetCache& GetCache() noexcept { return cache_; }
};

} // namespace sixm::streaming