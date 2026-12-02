#pragma once

#include <sixm/exports.h>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <type_traits>

namespace sixm {

// -----------------------------------------------------------------------------
// Fundamental Types (mirroring FiveM/CitizenFX types)
// -----------------------------------------------------------------------------

using int8   = std::int8_t;
using int16  = std::int16_t;
using int32  = std::int32_t;
using int64  = std::int64_t;

using uint8  = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;
using uint64 = std::uint64_t;

using float32 = float;
using float64 = double;

// -----------------------------------------------------------------------------
// GTA VI / RAGE 9 Specific Types
// -----------------------------------------------------------------------------

// Entity handle (32-bit in GTA V, likely 64-bit in GTA VI for larger worlds)
using EntityHandle   = uint64;
using PlayerHandle   = uint32;
using VehicleHandle  = uint64;
using PedHandle      = uint64;
using ObjectHandle   = uint64;
using PickupHandle   = uint64;

// Network IDs (OneSync v2 uses 64-bit net IDs)
using NetID          = uint64;
using StateBagID     = uint64;

// Script/Resource IDs
using ScriptID       = uint32;
using ResourceID     = uint32;

// Asset IDs (RAGE 9 uses 64-bit asset hashes)
using AssetHash      = uint64;
using ModelHash      = uint64;
using TextureHash    = uint64;

// -----------------------------------------------------------------------------
// Constants
// -----------------------------------------------------------------------------
inline constexpr EntityHandle  INVALID_ENTITY_HANDLE  = std::numeric_limits<EntityHandle>::max();
inline constexpr PlayerHandle  INVALID_PLAYER_HANDLE  = std::numeric_limits<PlayerHandle>::max();
inline constexpr NetID         INVALID_NET_ID         = 0;
inline constexpr StateBagID    INVALID_STATE_BAG_ID   = 0;
inline constexpr ScriptID      INVALID_SCRIPT_ID      = 0;
inline constexpr ResourceID    INVALID_RESOURCE_ID    = 0;
inline constexpr AssetHash     INVALID_ASSET_HASH     = 0;

// -----------------------------------------------------------------------------
// Vector Types (matching RAGE math)
// -----------------------------------------------------------------------------
struct SIXM_SHARED_API Vector3 {
    float x, y, z;

    constexpr Vector3() noexcept : x(0), y(0), z(0) {}
    constexpr Vector3(float x_, float y_, float z_) noexcept : x(x_), y(y_), z(z_) {}

    constexpr Vector3& operator+=(const Vector3& other) noexcept { x += other.x; y += other.y; z += other.z; return *this; }
    constexpr Vector3& operator-=(const Vector3& other) noexcept { x -= other.x; y -= other.y; z -= other.z; return *this; }
    constexpr Vector3& operator*=(float scalar) noexcept { x *= scalar; y *= scalar; z *= scalar; return *this; }
    constexpr Vector3& operator/=(float scalar) noexcept { x /= scalar; y /= scalar; z /= scalar; return *this; }

    [[nodiscard]] constexpr float Length() const noexcept { return std::sqrt(x*x + y*y + z*z); }
    [[nodiscard]] constexpr float LengthSquared() const noexcept { return x*x + y*y + z*z; }
    [[nodiscard]] constexpr Vector3 Normalized() const noexcept {
        float len = Length();
        return len > 0 ? Vector3(x/len, y/len, z/len) : Vector3(0, 0, 0);
    }
};

struct SIXM_SHARED_API Vector4 {
    float x, y, z, w;

    constexpr Vector4() noexcept : x(0), y(0), z(0), w(1) {}
    constexpr Vector4(float x_, float y_, float z_, float w_) noexcept : x(x_), y(y_), z(z_), w(w_) {}
};

struct SIXM_SHARED_API Quaternion {
    float x, y, z, w;

    constexpr Quaternion() noexcept : x(0), y(0), z(0), w(1) {}
    constexpr Quaternion(float x_, float y_, float z_, float w_) noexcept : x(x_), y(y_), z(z_), w(w_) {}
};

// -----------------------------------------------------------------------------
// Matrix (4x4 column-major, matching RAGE)
// -----------------------------------------------------------------------------
struct SIXM_SHARED_API Matrix4x4 {
    float m[16];

    constexpr Matrix4x4() noexcept {
        for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }

    [[nodiscard]] constexpr Vector3 GetPosition() const noexcept {
        return Vector3(m[12], m[13], m[14]);
    }

    [[nodiscard]] constexpr void SetPosition(const Vector3& pos) noexcept {
        m[12] = pos.x; m[13] = pos.y; m[14] = pos.z;
    }
};

// -----------------------------------------------------------------------------
// Color
// -----------------------------------------------------------------------------
struct SIXM_SHARED_API Color {
    uint8 r, g, b, a;

    constexpr Color() noexcept : r(0), g(0), b(0), a(255) {}
    constexpr Color(uint8 r_, uint8 g_, uint8 b_, uint8 a_ = 255) noexcept : r(r_), g(g_), b(b_), a(a_) {}
    constexpr Color(float r_, float g_, float b_, float a_ = 1.0f) noexcept
        : r(static_cast<uint8>(r_ * 255)), g(static_cast<uint8>(g_ * 255)),
          b(static_cast<uint8>(b_ * 255)), a(static_cast<uint8>(a_ * 255)) {}
};

// -----------------------------------------------------------------------------
// Rect / Bounds
// -----------------------------------------------------------------------------
struct SIXM_SHARED_API Rect {
    float x, y, w, h;

    constexpr Rect() noexcept : x(0), y(0), w(0), h(0) {}
    constexpr Rect(float x_, float y_, float w_, float h_) noexcept : x(x_), y(y_), w(w_), h(h_) {}

    [[nodiscard]] constexpr bool Contains(float px, float py) const noexcept {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct SIXM_SHARED_API Bounds {
    Vector3 min, max;

    constexpr Bounds() noexcept : min(0,0,0), max(0,0,0) {}
    constexpr Bounds(const Vector3& min_, const Vector3& max_) noexcept : min(min_), max(max_) {}

    [[nodiscard]] constexpr Vector3 Center() const noexcept { return (min + max) * 0.5f; }
    [[nodiscard]] constexpr Vector3 Size() const noexcept { return max - min; }
    [[nodiscard]] constexpr bool Contains(const Vector3& point) const noexcept {
        return point.x >= min.x && point.x <= max.x &&
               point.y >= min.y && point.y <= max.y &&
               point.z >= min.z && point.z <= max.z;
    }
};

// -----------------------------------------------------------------------------
// Bit Flags Helper
// -----------------------------------------------------------------------------
template<typename Enum>
constexpr auto operator|(Enum a, Enum b) noexcept
    -> std::enable_if_t<std::is_enum_v<Enum>, std::underlying_type_t<Enum>>
{ return static_cast<std::underlying_type_t<Enum>>(a) | static_cast<std::underlying_type_t<Enum>>(b); }

template<typename Enum>
constexpr auto operator&(Enum a, Enum b) noexcept
    -> std::enable_if_t<std::is_enum_v<Enum>, std::underlying_type_t<Enum>>
{ return static_cast<std::underlying_type_t<Enum>>(a) & static_cast<std::underlying_type_t<Enum>>(b); }

template<typename Enum>
constexpr auto operator~(Enum a) noexcept
    -> std::enable_if_t<std::is_enum_v<Enum>, std::underlying_type_t<Enum>>
{ return ~static_cast<std::underlying_type_t<Enum>>(a); }

template<typename Enum>
constexpr auto& operator|=(Enum& a, Enum b) noexcept
    -> std::enable_if_t<std::is_enum_v<Enum>, Enum&>
{ return a = a | b; }

template<typename Enum>
constexpr auto& operator&=(Enum& a, Enum b) noexcept
    -> std::enable_if_t<std::is_enum_v<Enum>, Enum&>
{ return a = a & b; }

// -----------------------------------------------------------------------------
// Result Type (Error Handling)
// -----------------------------------------------------------------------------
enum class ErrorCode : int32 {
    Success = 0,
    Unknown = -1,
    InvalidArgument = -2,
    NotFound = -3,
    AlreadyExists = -4,
    PermissionDenied = -5,
    OutOfMemory = -6,
    Timeout = -7,
    NetworkError = -8,
    SerializationError = -9,
    ScriptError = -10,
    AssetError = -11,
    VersionMismatch = -12,
};

template<typename T>
class SIXM_SHARED_API Result {
    T value_;
    ErrorCode error_;

public:
    constexpr Result(T&& v) noexcept : value_(std::move(v)), error_(ErrorCode::Success) {}
    constexpr Result(const T& v) noexcept : value_(v), error_(ErrorCode::Success) {}
    constexpr Result(ErrorCode e) noexcept : error_(e) {}

    [[nodiscard]] constexpr bool IsSuccess() const noexcept { return error_ == ErrorCode::Success; }
    [[nodiscard]] constexpr bool IsError() const noexcept { return error_ != ErrorCode::Success; }
    [[nodiscard]] constexpr ErrorCode Error() const noexcept { return error_; }

    [[nodiscard]] constexpr T& Value() & noexcept { return value_; }
    [[nodiscard]] constexpr const T& Value() const& noexcept { return value_; }
    [[nodiscard]] constexpr T&& Value() && noexcept { return std::move(value_); }

    [[nodiscard]] constexpr T ValueOr(T&& default_) const noexcept {
        return IsSuccess() ? value_ : std::forward<T>(default_);
    }
};

// Specialization for void
template<>
class SIXM_SHARED_API Result<void> {
    ErrorCode error_;

public:
    constexpr Result() noexcept : error_(ErrorCode::Success) {}
    constexpr Result(ErrorCode e) noexcept : error_(e) {}

    [[nodiscard]] constexpr bool IsSuccess() const noexcept { return error_ == ErrorCode::Success; }
    [[nodiscard]] constexpr bool IsError() const noexcept { return error_ != ErrorCode::Success; }
    [[nodiscard]] constexpr ErrorCode Error() const noexcept { return error_; }
};

} // namespace sixm