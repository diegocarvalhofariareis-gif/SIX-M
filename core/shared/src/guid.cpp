#include <sixm/guid.hpp>
#include <sixm/hash.hpp>
#include <openssl/sha.h>
#include <sstream>
#include <iomanip>
#include <random>

namespace sixm {

Guid Guid::NewGuid(const Guid& namespace_, std::string_view name) noexcept {
    // UUID v5: SHA-1(namespace + name)
    std::string input;
    input.resize(16 + name.size());
    std::memcpy(input.data(), namespace_.data_.data(), 16);
    std::memcpy(input.data() + 16, name.data(), name.size());

    unsigned char sha1_hash[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char*>(input.data()), input.size(), sha1_hash);

    Guid g;
    std::memcpy(g.data_.data(), sha1_hash, 16);

    // Set version (5) and variant (RFC 4122)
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

} // namespace sixm