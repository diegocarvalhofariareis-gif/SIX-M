#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <array>
#include <random>
#include <string>
#include <string_view>

namespace sixm {

// -----------------------------------------------------------------------------
// GUID / UUID (128-bit, RFC 4122 compliant)
// Used for: Resource IDs, Asset IDs, Network IDs, Player IDs, etc.
// -----------------------------------------------------------------------------
class SIXM_SHARED_API Guid {
    std::array<uint8, 16> data_;

public:
    constexpr Guid() noexcept : data_{} {}
    constexpr explicit Guid(const std::array<uint8, 16>& d) noexcept : data_(d) {}

    // Create from bytes (little-endian)
    static Guid FromBytes(const uint8* bytes) noexcept {
        Guid g;
        std::copy(bytes, bytes + 16, g.data_.begin());
        return g;
    }

    // Generate random UUID v4
    static Guid NewGuid() noexcept {
        static std::random_device rd;
        static std::mt19937_64 gen(rd());
        static std::uniform_int_distribution<uint64> dist;

        Guid g;
        uint64 part1 = dist(gen);
        uint64 part2 = dist(gen);

        std::memcpy(g.data_.data(), &part1, 8);
        std::memcpy(g.data_.data() + 8, &part2, 8);

        // Set version (4) and variant (RFC 4122)
        g.data_[6] = (g.data_[6] & 0x0F) | 0x40; // Version 4
        g.data_[8] = (g.data_[8] & 0x3F) | 0x80; // Variant 10

        return g;
    }

    // Generate name-based UUID v5 (SHA-1 namespace + name)
    static Guid NewGuid(const Guid& namespace_, std::string_view name) noexcept;

    // Parse from string (xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx)
    static SIXM_NODISCARD Result<Guid> Parse(std::string_view str) noexcept;

    // Parse from string without dashes
    static SIXM_NODISCARD Result<Guid> ParseHex(std::string_view str) noexcept;

    // -------------------------------------------------------------------------
    // Accessors
    // -------------------------------------------------------------------------
    [[nodiscard]] constexpr const std::array<uint8, 16>& Bytes() const noexcept { return data_; }
    [[nodiscard]] constexpr uint8* MutableBytes() noexcept { return data_.data(); }
    [[nodiscard]] constexpr const uint8* Data() const noexcept { return data_.data(); }
    [[nodiscard]] constexpr uint64 Part1() const noexcept {
        uint64 v; std::memcpy(&v, data_.data(), 8); return v;
    }
    [[nodiscard]] constexpr uint64 Part2() const noexcept {
        uint64 v; std::memcpy(&v, data_.data() + 8, 8); return v;
    }

    // -------------------------------------------------------------------------
    // String Conversion
    // -------------------------------------------------------------------------
    [[nodiscard]] std::string ToString() const noexcept;
    [[nodiscard]] std::string ToHexString() const noexcept;

    // -------------------------------------------------------------------------
    // Comparison
    // -------------------------------------------------------------------------
    [[nodiscard]] constexpr bool operator==(const Guid& other) const noexcept { return data_ == other.data_; }
    [[nodiscard]] constexpr bool operator!=(const Guid& other) const noexcept { return data_ != other.data_; }
    [[nodiscard]] constexpr bool operator<(const Guid& other) const noexcept { return data_ < other.data_; }

    // -------------------------------------------------------------------------
    // Hash Support
    // -------------------------------------------------------------------------
    [[nodiscard]] constexpr size_t Hash() const noexcept {
        // FNV-1a hash of the 16 bytes
        size_t h = 14695981039346656037ull;
        for (uint8 b : data_) {
            h ^= b;
            h *= 1099511628211ull;
        }
        return h;
    }
};

// -----------------------------------------------------------------------------
// Specialized GUID Types (Type-Safe Wrappers)
// -----------------------------------------------------------------------------
#define SIXM_DECLARE_GUID_TYPE(Name) \
    struct Name { \
        Guid value; \
        constexpr Name() noexcept = default; \
        constexpr explicit Name(const Guid& g) noexcept : value(g) {} \
        constexpr explicit Name(Guid&& g) noexcept : value(std::move(g)) {} \
        [[nodiscard]] constexpr const Guid& Get() const noexcept { return value; } \
        [[nodiscard]] constexpr operator const Guid&() const noexcept { return value; } \
        [[nodiscard]] constexpr bool operator==(const Name& other) const noexcept { return value == other.value; } \
        [[nodiscard]] constexpr bool operator!=(const Name& other) const noexcept { return value != other.value; } \
        [[nodiscard]] constexpr size_t Hash() const noexcept { return value.Hash(); } \
        static Name New() noexcept { return Name(Guid::NewGuid()); } \
    }

SIXM_DECLARE_GUID_TYPE(ResourceGuid);
SIXM_DECLARE_GUID_TYPE(AssetGuid);
SIXM_DECLARE_GUID_TYPE(NetGuid);
SIXM_DECLARE_GUID_TYPE(StateBagGuid);
SIXM_DECLARE_GUID_TYPE(PlayerGuid);
SIXM_DECLARE_GUID_TYPE(ScriptGuid);

// -----------------------------------------------------------------------------
// std::hash Specializations
// -----------------------------------------------------------------------------
} // namespace sixm

namespace std {
    template<> struct hash<sixm::Guid> {
        size_t operator()(const sixm::Guid& g) const noexcept { return g.Hash(); }
    };
    template<> struct hash<sixm::ResourceGuid> { size_t operator()(const sixm::ResourceGuid& g) const noexcept { return g.Hash(); } };
    template<> struct hash<sixm::AssetGuid>    { size_t operator()(const sixm::AssetGuid& g) const noexcept { return g.Hash(); } };
    template<> struct hash<sixm::NetGuid>      { size_t operator()(const sixm::NetGuid& g) const noexcept { return g.Hash(); } };
    template<> struct hash<sixm::StateBagGuid> { size_t operator()(const sixm::StateBagGuid& g) const noexcept { return g.Hash(); } };
    template<> struct hash<sixm::PlayerGuid>   { size_t operator()(const sixm::PlayerGuid& g) const noexcept { return g.Hash(); } };
    template<> struct hash<sixm::ScriptGuid>   { size_t operator()(const sixm::ScriptGuid& g) const noexcept { return g.Hash(); } };
}