#include <sixm/hash.hpp>
#include <cstring>

namespace sixm {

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