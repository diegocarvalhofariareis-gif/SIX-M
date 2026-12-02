#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <string_view>
#include <cstdint>

namespace sixm {

// -----------------------------------------------------------------------------
// Hash Functions (Matching RAGE/Jenkins/FNV used in GTA)
// -----------------------------------------------------------------------------

// Jenkins One-at-a-Time Hash (used in GTA for string hashing)
[[nodiscard]] SIXM_SHARED_API uint32 JenkinsHash(std::string_view str) noexcept;
[[nodiscard]] SIXM_SHARED_API uint32 JenkinsHash(const void* data, size_t len) noexcept;

// RAGE Hash (GTA V uses this for model names, etc.)
// GTA VI likely uses 64-bit version
[[nodiscard]] SIXM_SHARED_API uint32 RageHash32(std::string_view str) noexcept;
[[nodiscard]] SIXM_SHARED_API uint64 RageHash64(std::string_view str) noexcept;

// FNV-1a (Fast, good distribution)
[[nodiscard]] SIXM_FORCE_INLINE uint32 Fnv1a32(std::string_view str) noexcept {
    uint32 hash = 2166136261u;
    for (char c : str) {
        hash ^= static_cast<uint8>(c);
        hash *= 16777619u;
    }
    return hash;
}

[[nodiscard]] SIXM_FORCE_INLINE uint64 Fnv1a64(std::string_view str) noexcept {
    uint64 hash = 14695981039346656037ull;
    for (char c : str) {
        hash ^= static_cast<uint8>(c);
        hash *= 1099511628211ull;
    }
    return hash;
}

// xxHash64 (Fast, high quality) - for asset hashing
[[nodiscard]] SIXM_SHARED_API uint64 XxHash64(const void* data, size_t len, uint64 seed = 0) noexcept;
[[nodiscard]] SIXM_FORCE_INLINE uint64 XxHash64(std::string_view str, uint64 seed = 0) noexcept {
    return XxHash64(str.data(), str.size(), seed);
}

// -----------------------------------------------------------------------------
// Compile-Time Hashing (for native registration, etc.)
// -----------------------------------------------------------------------------
constexpr uint32 ConstFnv1a32(const char* str, uint32 hash = 2166136261u) noexcept {
    return *str ? ConstFnv1a32(str + 1, (hash ^ static_cast<uint8>(*str)) * 16777619u) : hash;
}

constexpr uint64 ConstFnv1a64(const char* str, uint64 hash = 14695981039346656037ull) noexcept {
    return *str ? ConstFnv1a64(str + 1, (hash ^ static_cast<uint8>(*str)) * 1099511628211ull) : hash;
}

// Usage: constexpr auto HASH_MODEL_ADDER = sixm::ConstFnv1a64("adder");

// -----------------------------------------------------------------------------
// Hash Combining
// -----------------------------------------------------------------------------
[[nodiscard]] SIXM_FORCE_INLINE uint64 HashCombine(uint64 a, uint64 b) noexcept {
    // SplitMix64-inspired
    a ^= b + 0x9e3779b97f4a7c15ull + (a << 6) + (a >> 2);
    return a;
}

[[nodiscard]] SIXM_FORCE_INLINE uint32 HashCombine(uint32 a, uint32 b) noexcept {
    a ^= b + 0x9e3779b9u + (a << 6) + (a >> 2);
    return a;
}

template<typename... Args>
[[nodiscard]] constexpr uint64 HashCombineMultiple(uint64 seed, Args... args) noexcept {
    return (HashCombine(seed, args.Hash()), ...);
}

// -----------------------------------------------------------------------------
// Asset Hash (64-bit, used for model/texture/dictionary lookups)
// -----------------------------------------------------------------------------
using AssetHash = uint64;

[[nodiscard]] SIXM_FORCE_INLINE AssetHash MakeAssetHash(std::string_view name) noexcept {
    return RageHash64(name);
}

[[nodiscard]] SIXM_FORCE_INLINE AssetHash MakeAssetHash(const char* name) noexcept {
    return RageHash64(name);
}

// -----------------------------------------------------------------------------
// String Hash Literals
// -----------------------------------------------------------------------------
inline namespace literals {
    [[nodiscard]] constexpr uint32 operator""_h32(const char* str, size_t) noexcept {
        return ConstFnv1a32(str);
    }
    [[nodiscard]] constexpr uint64 operator""_h64(const char* str, size_t) noexcept {
        return ConstFnv1a64(str);
    }
}

} // namespace sixm