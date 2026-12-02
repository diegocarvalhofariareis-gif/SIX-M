#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <charconv>
#include <algorithm>
#include <cctype>

namespace sixm {

// -----------------------------------------------------------------------------
// String Utilities (High-Performance, Game-Ready)
// -----------------------------------------------------------------------------

// Case-insensitive comparison
[[nodiscard]] SIXM_SHARED_API bool IEquals(std::string_view a, std::string_view b) noexcept;
[[nodiscard]] SIXM_SHARED_API bool IStartsWith(std::string_view str, std::string_view prefix) noexcept;
[[nodiscard]] SIXM_SHARED_API bool IEndsWith(std::string_view str, std::string_view suffix) noexcept;

// Trimming
[[nodiscard]] SIXM_SHARED_API std::string_view TrimLeft(std::string_view str, std::string_view chars = " \t\n\r\v\f") noexcept;
[[nodiscard]] SIXM_SHARED_API std::string_view TrimRight(std::string_view str, std::string_view chars = " \t\n\r\v\f") noexcept;
[[nodiscard]] SIXM_SHARED_API std::string_view Trim(std::string_view str, std::string_view chars = " \t\n\r\v\f") noexcept;
[[nodiscard]] SIXM_SHARED_API std::string TrimCopy(std::string_view str, std::string_view chars = " \t\n\r\v\f") noexcept;

// Splitting
[[nodiscard]] SIXM_SHARED_API std::vector<std::string_view> Split(std::string_view str, std::string_view delim, bool keep_empty = false) noexcept;
[[nodiscard]] SIXM_SHARED_API std::vector<std::string_view> SplitLines(std::string_view str, bool keep_empty = false) noexcept;
[[nodiscard]] SIXM_SHARED_API std::pair<std::string_view, std::string_view> SplitFirst(std::string_view str, std::string_view delim) noexcept;
[[nodiscard]] SIXM_SHARED_API std::pair<std::string_view, std::string_view> SplitLast(std::string_view str, std::string_view delim) noexcept;

// Joining
template<typename Range>
[[nodiscard]] std::string Join(const Range& parts, std::string_view delim) {
    std::string result;
    bool first = true;
    for (const auto& part : parts) {
        if (!first) result += delim;
        first = false;
        result += part;
    }
    return result;
}

// Replacement
[[nodiscard]] SIXM_SHARED_API std::string Replace(std::string_view str, std::string_view from, std::string_view to) noexcept;
[[nodiscard]] SIXM_SHARED_API std::string ReplaceAll(std::string_view str, std::string_view from, std::string_view to) noexcept;

// Prefix/Suffix
[[nodiscard]] SIXM_FORCE_INLINE bool StartsWith(std::string_view str, std::string_view prefix) noexcept {
    return str.size() >= prefix.size() && str.compare(0, prefix.size(), prefix) == 0;
}

[[nodiscard]] SIXM_FORCE_INLINE bool EndsWith(std::string_view str, std::string_view suffix) noexcept {
    return str.size() >= suffix.size() && str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Case conversion (ASCII only, fast)
[[nodiscard]] SIXM_SHARED_API std::string ToLower(std::string_view str) noexcept;
[[nodiscard]] SIXM_SHARED_API std::string ToUpper(std::string_view str) noexcept;
void ToLowerInPlace(std::string& str) noexcept;
void ToUpperInPlace(std::string& str) noexcept;

// Numeric parsing (fast, no locale)
[[nodiscard]] SIXM_SHARED_API std::optional<int64> ParseInt(std::string_view str, int base = 10) noexcept;
[[nodiscard]] SIXM_SHARED_API std::optional<uint64> ParseUInt(std::string_view str, int base = 10) noexcept;
[[nodiscard]] SIXM_SHARED_API std::optional<double> ParseFloat(std::string_view str) noexcept;

[[nodiscard]] SIXM_FORCE_INLINE int64 ParseIntOr(std::string_view str, int64 def, int base = 10) noexcept {
    return ParseInt(str, base).value_or(def);
}

[[nodiscard]] SIXM_FORCE_INLINE double ParseFloatOr(std::string_view str, double def) noexcept {
    return ParseFloat(str).value_or(def);
}

// Formatting (itoa/ftoa fast paths)
[[nodiscard]] SIXM_SHARED_API std::string FormatInt(int64 value, int base = 10) noexcept;
[[nodiscard]] SIXM_SHARED_API std::string FormatUInt(uint64 value, int base = 10) noexcept;
[[nodiscard]] SIXM_SHARED_API std::string FormatFloat(double value, int precision = 6) noexcept;
[[nodiscard]] SIXM_SHARED_API std::string FormatBytes(uint64 bytes) noexcept; // "1.5 MB"

// String building (efficient)
class SIXM_SHARED_API StringBuilder {
    std::string buffer_;

public:
    StringBuilder() = default;
    explicit StringBuilder(size_t reserve) { buffer_.reserve(reserve); }

    StringBuilder& Append(std::string_view str) { buffer_ += str; return *this; }
    StringBuilder& Append(char c) { buffer_ += c; return *this; }
    StringBuilder& Append(int64 v) { buffer_ += FormatInt(v); return *this; }
    StringBuilder& Append(uint64 v) { buffer_ += FormatUInt(v); return *this; }
    StringBuilder& Append(double v, int prec = 6) { buffer_ += FormatFloat(v, prec); return *this; }
    StringBuilder& Append(void* ptr) { buffer_ += fmt::format("{:p}", ptr); return *this; }

    template<typename... Args>
    StringBuilder& AppendFormat(std::string_view fmt, Args&&... args) {
        buffer_ += fmt::format(fmt, std::forward<Args>(args)...);
        return *this;
    }

    [[nodiscard]] std::string_view View() const noexcept { return buffer_; }
    [[nodiscard]] std::string ToString() && { return std::move(buffer_); }
    [[nodiscard]] const std::string& Str() const noexcept { return buffer_; }
    void Clear() { buffer_.clear(); }
    [[nodiscard]] size_t Size() const noexcept { return buffer_.size(); }
    [[nodiscard]] size_t Capacity() const noexcept { return buffer_.capacity(); }
    void Reserve(size_t n) { buffer_.reserve(n); }
};

// Path manipulation (cross-platform)
namespace path {
    [[nodiscard]] SIXM_SHARED_API std::string Join(std::string_view a, std::string_view b) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string Join(std::initializer_list<std::string_view> parts) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string Normalize(std::string_view path) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string GetDirectory(std::string_view path) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string GetFilename(std::string_view path) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string GetStem(std::string_view path) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string GetExtension(std::string_view path) noexcept;
    [[nodiscard]] SIXM_SHARED_API bool IsAbsolute(std::string_view path) noexcept;
    [[nodiscard]] SIXM_SHARED_API std::string MakeRelative(std::string_view from, std::string_view to) noexcept;
}

// Pattern matching (glob/wildcard)
[[nodiscard]] SIXM_SHARED_API bool MatchGlob(std::string_view str, std::string_view pattern) noexcept;
[[nodiscard]] SIXM_SHARED_API bool MatchRegex(std::string_view str, std::string_view pattern) noexcept;

// String interning (for frequent strings like native names)
class SIXM_SHARED_API StringInterner {
    std::unordered_map<std::string, std::string_view> pool_;
    std::vector<std::string> storage_;
    std::mutex mutex_;

public:
    [[nodiscard]] std::string_view Intern(std::string_view str);
    [[nodiscard]] std::string_view Intern(const char* str);
    [[nodiscard]] size_t Size() const noexcept;
    void Clear() noexcept;
};

// -----------------------------------------------------------------------------
// String Literals
// -----------------------------------------------------------------------------
inline namespace literals {
    [[nodiscard]] constexpr std::string_view operator""_sv(const char* str, size_t len) noexcept {
        return std::string_view(str, len);
    }
}

} // namespace sixm