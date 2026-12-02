#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <utility>
#include <new>

namespace sixm {

// -----------------------------------------------------------------------------
// Error Codes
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
    NotImplemented = -13,
    Cancelled = -14,
    Busy = -15,
    Corrupted = -16,
    Unsupported = -17,
};

constexpr bool IsSuccess(ErrorCode ec) noexcept { return ec == ErrorCode::Success; }
constexpr bool IsError(ErrorCode ec) noexcept { return ec != ErrorCode::Success; }

// -----------------------------------------------------------------------------
// Result<T> - Monadic Error Handling
// -----------------------------------------------------------------------------
template<typename T>
class Result {
    union {
        T value_;
        ErrorCode error_;
    };
    bool has_value_;

    void DestroyValue() noexcept {
        if (has_value_) {
            value_.~T();
        }
    }

public:
    // Success constructors
    Result() noexcept : error_(ErrorCode::Success), has_value_(false) {}
    Result(T&& v) noexcept : value_(std::move(v)), has_value_(true) {}
    Result(const T& v) noexcept : value_(v), has_value_(true) {}

    // Error constructor
    Result(ErrorCode e) noexcept : error_(e), has_value_(false) {}

    // Copy/Move
    Result(const Result& other) noexcept {
        if (other.has_value_) {
            new (&value_) T(other.value_);
            has_value_ = true;
        } else {
            error_ = other.error_;
            has_value_ = false;
        }
    }

    Result(Result&& other) noexcept {
        if (other.has_value_) {
            new (&value_) T(std::move(other.value_));
            has_value_ = true;
        } else {
            error_ = other.error_;
            has_value_ = false;
        }
    }

    ~Result() { DestroyValue(); }

    Result& operator=(const Result& other) noexcept {
        if (this != &other) {
            DestroyValue();
            if (other.has_value_) {
                new (&value_) T(other.value_);
                has_value_ = true;
            } else {
                error_ = other.error_;
                has_value_ = false;
            }
        }
        return *this;
    }

    Result& operator=(Result&& other) noexcept {
        if (this != &other) {
            DestroyValue();
            if (other.has_value_) {
                new (&value_) T(std::move(other.value_));
                has_value_ = true;
            } else {
                error_ = other.error_;
                has_value_ = false;
            }
        }
        return *this;
    }

    Result& operator=(ErrorCode e) noexcept {
        DestroyValue();
        error_ = e;
        has_value_ = false;
        return *this;
    }

    // Status
    [[nodiscard]] constexpr bool IsSuccess() const noexcept { return has_value_; }
    [[nodiscard]] constexpr bool IsError() const noexcept { return !has_value_; }
    [[nodiscard]] constexpr ErrorCode Error() const noexcept { return has_value_ ? ErrorCode::Success : error_; }

    // Value access
    [[nodiscard]] T& Value() & noexcept {
        return value_;
    }
    [[nodiscard]] const T& Value() const& noexcept {
        return value_;
    }
    [[nodiscard]] T&& Value() && noexcept {
        return std::move(value_);
    }

    [[nodiscard]] T ValueOr(T&& default_) const noexcept {
        return has_value_ ? value_ : std::forward<T>(default_);
    }

    // Monadic operations
    template<typename F>
    auto AndThen(F&& f) & noexcept -> Result<decltype(f(std::declval<T&>()))> {
        using U = decltype(f(std::declval<T&>()));
        if (!has_value_) return Result<U>(error_);
        try {
            return f(value_);
        } catch (...) {
            return Result<U>(ErrorCode::Unknown);
        }
    }

    template<typename F>
    auto AndThen(F&& f) && noexcept -> Result<decltype(f(std::declval<T&&>()))> {
        using U = decltype(f(std::declval<T&&>()));
        if (!has_value_) return Result<U>(error_);
        try {
            return f(std::move(value_));
        } catch (...) {
            return Result<U>(ErrorCode::Unknown);
        }
    }

    template<typename F>
    auto Map(F&& f) & noexcept -> Result<decltype(f(std::declval<T&>()))> {
        using U = decltype(f(std::declval<T&>()));
        if (!has_value_) return Result<U>(error_);
        try {
            return Result<U>(f(value_));
        } catch (...) {
            return Result<U>(ErrorCode::Unknown);
        }
    }

    template<typename F>
    auto Map(F&& f) && noexcept -> Result<decltype(f(std::declval<T&&>()))> {
        using U = decltype(f(std::declval<T&&>()));
        if (!has_value_) return Result<U>(error_);
        try {
            return Result<U>(f(std::move(value_)));
        } catch (...) {
            return Result<U>(ErrorCode::Unknown);
        }
    }

    // Error handling
    template<typename F>
    Result MapError(F&& f) noexcept {
        if (has_value_) return *this;
        try {
            return Result(f(error_));
        } catch (...) {
            return Result(ErrorCode::Unknown);
        }
    }

    // Unwrap (throws on error)
    [[nodiscard]] T Unwrap() & {
        if (!has_value_) throw std::runtime_error("Result is error");
        return value_;
    }
    [[nodiscard]] const T Unwrap() const& {
        if (!has_value_) throw std::runtime_error("Result is error");
        return value_;
    }
    [[nodiscard]] T Unwrap() && {
        if (!has_value_) throw std::runtime_error("Result is error");
        return std::move(value_);
    }
};

// Specialization for void
template<>
class Result<void> {
    ErrorCode error_;
    bool has_value_;

public:
    Result() noexcept : error_(ErrorCode::Success), has_value_(true) {}
    Result(ErrorCode e) noexcept : error_(e), has_value_(false) {}

    Result(const Result&) = default;
    Result(Result&&) = default;
    Result& operator=(const Result&) = default;
    Result& operator=(Result&&) = default;

    [[nodiscard]] constexpr bool IsSuccess() const noexcept { return has_value_; }
    [[nodiscard]] constexpr bool IsError() const noexcept { return !has_value_; }
    [[nodiscard]] constexpr ErrorCode Error() const noexcept { return has_value_ ? ErrorCode::Success : error_; }

    template<typename F>
    auto AndThen(F&& f) & noexcept -> Result<decltype(f())> {
        using U = decltype(f());
        if (!has_value_) return Result<U>(error_);
        try {
            return f();
        } catch (...) {
            return Result<U>(ErrorCode::Unknown);
        }
    }

    template<typename F>
    auto AndThen(F&& f) && noexcept -> Result<decltype(f())> {
        using U = decltype(f());
        if (!has_value_) return Result<U>(error_);
        try {
            return f();
        } catch (...) {
            return Result<U>(ErrorCode::Unknown);
        }
    }

    template<typename F>
    Result MapError(F&& f) noexcept {
        if (has_value_) return *this;
        try {
            return Result(f(error_));
        } catch (...) {
            return Result(ErrorCode::Unknown);
        }
    }
};

// -----------------------------------------------------------------------------
// Helper Functions
// -----------------------------------------------------------------------------
template<typename T>
[[nodiscard]] Result<T> Success(T&& value) noexcept {
    return Result<T>(std::forward<T>(value));
}

template<typename T>
[[nodiscard]] Result<T> Failure(ErrorCode error) noexcept {
    return Result<T>(error);
}

[[nodiscard]] inline Result<void> Success() noexcept {
    return Result<void>();
}

[[nodiscard]] inline Result<void> Failure(ErrorCode error) noexcept {
    return Result<void>(error);
}

// -----------------------------------------------------------------------------
// Try Macro (for early return on error)
// -----------------------------------------------------------------------------
#define SIXM_TRY(expr) \
    ({ \
        auto&& _result = (expr); \
        if (!_result.IsSuccess()) return Failure<decltype(_result.Value())>(_result.Error()); \
        std::move(_result).Value(); \
    })

#define SIXM_TRY_VOID(expr) \
    ({ \
        auto&& _result = (expr); \
        if (!_result.IsSuccess()) return _result; \
    })

} // namespace sixm