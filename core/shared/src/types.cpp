#include <sixm/types.hpp>
#include <sixm/hash.hpp>
#include <random>
#include <sstream>
#include <iomanip>

namespace sixm {

// -----------------------------------------------------------------------------
// Guid Implementation
// -----------------------------------------------------------------------------
Guid Guid::NewGuid(const Guid& namespace_, std::string_view name) noexcept {
    // UUID v5: SHA-1(namespace + name)
    // Simplified implementation - in production use proper SHA-1
    std::hash<std::string_view> hasher;
    uint64 h = hasher(name) ^ namespace_.Part1();

    Guid g;
    std::memcpy(g.data_.data(), &h, 8);
    std::memcpy(g.data_.data() + 8, &namespace_.Part2(), 8);

    g.data_[6] = (g.data_[6] & 0x0F) | 0x50; // Version 5
    g.data_[8] = (g.data_[8] & 0x3F) | 0x80; // Variant 10

    return g;
}

Result<Guid> Guid::Parse(std::string_view str) noexcept {
    if (str.size() != 36) return ErrorCode::InvalidArgument;

    Guid g;
    const char* s = str.data();

    auto parse_hex = [](const char* p, int len, uint8* out) -> bool {
        for (int i = 0; i < len; i += 2) {
            char buf[3] = {p[i], p[i+1], 0};
            char* end;
            long val = std::strtol(buf, &end, 16);
            if (end != buf + 2) return false;
            *out++ = static_cast<uint8>(val);
        }
        return true;
    };

    if (!parse_hex(s, 8, g.data_.data())) return ErrorCode::InvalidArgument;
    if (s[8] != '-') return ErrorCode::InvalidArgument;
    if (!parse_hex(s + 9, 4, g.data_.data() + 4)) return ErrorCode::InvalidArgument;
    if (s[13] != '-') return ErrorCode::InvalidArgument;
    if (!parse_hex(s + 14, 4, g.data_.data() + 6)) return ErrorCode::InvalidArgument;
    if (s[18] != '-') return ErrorCode::InvalidArgument;
    if (!parse_hex(s + 19, 4, g.data_.data() + 8)) return ErrorCode::InvalidArgument;
    if (s[23] != '-') return ErrorCode::InvalidArgument;
    if (!parse_hex(s + 24, 12, g.data_.data() + 10)) return ErrorCode::InvalidArgument;

    return g;
}

Result<Guid> Guid::ParseHex(std::string_view str) noexcept {
    if (str.size() != 32) return ErrorCode::InvalidArgument;

    Guid g;
    const char* s = str.data();

    for (int i = 0; i < 16; ++i) {
        char buf[3] = {s[i*2], s[i*2+1], 0};
        char* end;
        long val = std::strtol(buf, &end, 16);
        if (end != buf + 2) return ErrorCode::InvalidArgument;
        g.data_[i] = static_cast<uint8>(val);
    }

    return g;
}

std::string Guid::ToString() const noexcept {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) oss << '-';
        oss << std::setw(2) << static_cast<int>(data_[i]);
    }
    return oss.str();
}

std::string Guid::ToHexString() const noexcept {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 16; ++i) {
        oss << std::setw(2) << static_cast<int>(data_[i]);
    }
    return oss.str();
}

// -----------------------------------------------------------------------------
// Hash Implementations
// -----------------------------------------------------------------------------
uint32 JenkinsHash(std::string_view str) noexcept {
    return JenkinsHash(str.data(), str.size());
}

uint32 JenkinsHash(const void* data, size_t len) noexcept {
    const uint8* key = static_cast<const uint8*>(data);
    uint32 hash = 0;

    for (size_t i = 0; i < len; ++i) {
        hash += key[i];
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }

    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);

    return hash;
}

uint32 RageHash32(std::string_view str) noexcept {
    uint32 hash = 0;
    for (char c : str) {
        c = std::tolower(static_cast<unsigned char>(c));
        hash = c + (hash << 6) + (hash << 16) - hash;
    }
    return hash;
}

uint64 RageHash64(std::string_view str) noexcept {
    uint64 hash = 0;
    for (char c : str) {
        c = std::tolower(static_cast<unsigned char>(c));
        hash = c + (hash << 6) + (hash << 16) - hash;
    }
    return hash;
}

uint64 XxHash64(const void* data, size_t len, uint64 seed) noexcept {
    const uint64 PRIME64_1 = 11400714785074694791ULL;
    const uint64 PRIME64_2 = 14029467366897019727ULL;
    const uint64 PRIME64_3 = 1609587929392839161ULL;
    const uint64 PRIME64_4 = 9650029242287828579ULL;
    const uint64 PRIME64_5 = 2870177450012600261ULL;

    const uint8* p = static_cast<const uint8*>(data);
    const uint8* end = p + len;
    uint64 hash;

    if (len >= 32) {
        uint64 v1 = seed + PRIME64_1 + PRIME64_2;
        uint64 v2 = seed + PRIME64_2;
        uint64 v3 = seed + 0;
        uint64 v4 = seed - PRIME64_1;

        do {
            v1 = (v1 + *reinterpret_cast<const uint64*>(p) * PRIME64_2);
            v1 = (v1 << 31) | (v1 >> 33);
            v1 *= PRIME64_1;
            p += 8;

            v2 = (v2 + *reinterpret_cast<const uint64*>(p) * PRIME64_2);
            v2 = (v2 << 31) | (v2 >> 33);
            v2 *= PRIME64_1;
            p += 8;

            v3 = (v3 + *reinterpret_cast<const uint64*>(p) * PRIME64_2);
            v3 = (v3 << 31) | (v3 >> 33);
            v3 *= PRIME64_1;
            p += 8;

            v4 = (v4 + *reinterpret_cast<const uint64*>(p) * PRIME64_2);
            v4 = (v4 << 31) | (v4 >> 33);
            v4 *= PRIME64_1;
            p += 8;
        } while (p <= end - 32);

        hash = (v1 << 1) | (v1 >> 63);
        hash += (v2 << 7) | (v2 >> 57);
        hash += (v3 << 12) | (v3 >> 52);
        hash += (v4 << 18) | (v4 >> 46);
    } else {
        hash = seed + PRIME64_5;
    }

    hash += len;

    while (p <= end - 8) {
        uint64 k1 = *reinterpret_cast<const uint64*>(p);
        k1 *= PRIME64_2;
        k1 = (k1 << 31) | (k1 >> 33);
        k1 *= PRIME64_1;
        hash ^= k1;
        hash = (hash << 27) | (hash >> 37);
        hash = hash * PRIME64_1 + PRIME64_4;
        p += 8;
    }

    if (p <= end - 4) {
        hash ^= *reinterpret_cast<const uint32*>(p) * PRIME64_1;
        hash = (hash << 23) | (hash >> 41);
        hash = hash * PRIME64_2 + PRIME64_3;
        p += 4;
    }

    while (p < end) {
        hash ^= *p * PRIME64_5;
        hash = (hash << 11) | (hash >> 53);
        hash *= PRIME64_1;
        p++;
    }

    hash ^= hash >> 33;
    hash *= PRIME64_2;
    hash ^= hash >> 29;
    hash *= PRIME64_3;
    hash ^= hash >> 32;

    return hash;
}

} // namespace sixm