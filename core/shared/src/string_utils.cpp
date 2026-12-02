#include <sixm/string_utils.hpp>
#include <sixm/hash.hpp>
#include <algorithm>
#include <cctype>
#include <charconv>
#include <regex>

namespace sixm {

bool IEquals(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

bool IStartsWith(std::string_view str, std::string_view prefix) noexcept {
    if (str.size() < prefix.size()) return false;
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(str[i])) !=
            std::tolower(static_cast<unsigned char>(prefix[i]))) {
            return false;
        }
    }
    return true;
}

bool IEndsWith(std::string_view str, std::string_view suffix) noexcept {
    if (str.size() < suffix.size()) return false;
    size_t offset = str.size() - suffix.size();
    for (size_t i = 0; i < suffix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(str[offset + i])) !=
            std::tolower(static_cast<unsigned char>(suffix[i]))) {
            return false;
        }
    }
    return true;
}

std::string_view TrimLeft(std::string_view str, std::string_view chars) noexcept {
    size_t start = 0;
    while (start < str.size() && chars.find(str[start]) != std::string_view::npos) {
        ++start;
    }
    return str.substr(start);
}

std::string_view TrimRight(std::string_view str, std::string_view chars) noexcept {
    size_t end = str.size();
    while (end > 0 && chars.find(str[end - 1]) != std::string_view::npos) {
        --end;
    }
    return str.substr(0, end);
}

std::string_view Trim(std::string_view str, std::string_view chars) noexcept {
    return TrimLeft(TrimRight(str, chars), chars);
}

std::string TrimCopy(std::string_view str, std::string_view chars) noexcept {
    return std::string(Trim(str, chars));
}

std::vector<std::string_view> Split(std::string_view str, std::string_view delim, bool keep_empty) noexcept {
    std::vector<std::string_view> result;
    if (delim.empty()) {
        result.push_back(str);
        return result;
    }

    size_t start = 0;
    while (true) {
        size_t pos = str.find(delim, start);
        if (pos == std::string_view::npos) {
            std::string_view token = str.substr(start);
            if (keep_empty || !token.empty()) result.push_back(token);
            break;
        }
        std::string_view token = str.substr(start, pos - start);
        if (keep_empty || !token.empty()) result.push_back(token);
        start = pos + delim.size();
    }
    return result;
}

std::vector<std::string_view> SplitLines(std::string_view str, bool keep_empty) noexcept {
    std::vector<std::string_view> result;
    size_t start = 0;
    while (start < str.size()) {
        size_t end = str.find('\n', start);
        if (end == std::string_view::npos) end = str.size();

        std::string_view line = str.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);

        if (keep_empty || !line.empty()) result.push_back(line);

        start = end + 1;
    }
    return result;
}

std::pair<std::string_view, std::string_view> SplitFirst(std::string_view str, std::string_view delim) noexcept {
    size_t pos = str.find(delim);
    if (pos == std::string_view::npos) {
        return {str, {}};
    }
    return {str.substr(0, pos), str.substr(pos + delim.size())};
}

std::pair<std::string_view, std::string_view> SplitLast(std::string_view str, std::string_view delim) noexcept {
    size_t pos = str.rfind(delim);
    if (pos == std::string_view::npos) {
        return {{}, str};
    }
    return {str.substr(0, pos), str.substr(pos + delim.size())};
}

std::string Replace(std::string_view str, std::string_view from, std::string_view to) noexcept {
    size_t pos = str.find(from);
    if (pos == std::string_view::npos) return std::string(str);

    std::string result;
    result.reserve(str.size() + to.size() - from.size());
    result += str.substr(0, pos);
    result += to;
    result += str.substr(pos + from.size());
    return result;
}

std::string ReplaceAll(std::string_view str, std::string_view from, std::string_view to) noexcept {
    if (from.empty()) return std::string(str);

    std::string result;
    result.reserve(str.size());

    size_t start = 0;
    while (true) {
        size_t pos = str.find(from, start);
        if (pos == std::string_view::npos) {
            result += str.substr(start);
            break;
        }
        result += str.substr(start, pos - start);
        result += to;
        start = pos + from.size();
    }
    return result;
}

std::string ToLower(std::string_view str) noexcept {
    std::string result(str);
    for (char& c : result) c = std::tolower(static_cast<unsigned char>(c));
    return result;
}

std::string ToUpper(std::string_view str) noexcept {
    std::string result(str);
    for (char& c : result) c = std::toupper(static_cast<unsigned char>(c));
    return result;
}

void ToLowerInPlace(std::string& str) noexcept {
    for (char& c : str) c = std::tolower(static_cast<unsigned char>(c));
}

void ToUpperInPlace(std::string& str) noexcept {
    for (char& c : str) c = std::toupper(static_cast<unsigned char>(c));
}

std::optional<int64> ParseInt(std::string_view str, int base) noexcept {
    str = Trim(str);
    if (str.empty()) return std::nullopt;

    int64 value = 0;
    auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value, base);
    if (ec != std::errc{} || ptr != str.data() + str.size()) return std::nullopt;
    return value;
}

std::optional<uint64> ParseUInt(std::string_view str, int base) noexcept {
    str = Trim(str);
    if (str.empty()) return std::nullopt;

    uint64 value = 0;
    auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value, base);
    if (ec != std::errc{} || ptr != str.data() + str.size()) return std::nullopt;
    return value;
}

std::optional<double> ParseFloat(std::string_view str) noexcept {
    str = Trim(str);
    if (str.empty()) return std::nullopt;

    double value = 0;
    auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value);
    if (ec != std::errc{} || ptr != str.data() + str.size()) return std::nullopt;
    return value;
}

std::string FormatInt(int64 value, int base) noexcept {
    if (base == 10) return std::to_string(value);

    char buf[64];
    char* p = buf + 63;
    *p = '\0';

    bool neg = value < 0;
    uint64 uval = neg ? -value : value;

    do {
        int digit = uval % base;
        *--p = (digit < 10) ? '0' + digit : 'a' + digit - 10;
        uval /= base;
    } while (uval > 0);

    if (neg) *--p = '-';

    return std::string(p);
}

std::string FormatUInt(uint64 value, int base) noexcept {
    if (base == 10) return std::to_string(value);

    char buf[64];
    char* p = buf + 63;
    *p = '\0';

    do {
        int digit = value % base;
        *--p = (digit < 10) ? '0' + digit : 'a' + digit - 10;
        value /= base;
    } while (value > 0);

    return std::string(p);
}

std::string FormatFloat(double value, int precision) noexcept {
    char buf[64];
    int len = std::snprintf(buf, sizeof(buf), "%.*f", precision, value);
    return std::string(buf, len);
}

std::string FormatBytes(uint64 bytes) noexcept {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit = 0;
    double value = static_cast<double>(bytes);

    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }

    char buf[32];
    int len = std::snprintf(buf, sizeof(buf), "%.2f %s", value, units[unit]);
    return std::string(buf, len);
}

namespace path {

std::string Join(std::string_view a, std::string_view b) noexcept {
    std::string result(a);
    if (!result.empty() && result.back() != '/' && result.back() != '\\') {
        result += '/';
    }
    result += b;
    return result;
}

std::string Join(std::initializer_list<std::string_view> parts) noexcept {
    std::string result;
    bool first = true;
    for (auto part : parts) {
        if (!first) result += '/';
        first = false;
        result += part;
    }
    return result;
}

std::string Normalize(std::string_view path) noexcept {
    std::string result;
    result.reserve(path.size());

    for (char c : path) {
        if (c == '\\') c = '/';
        if (c == '/' && !result.empty() && result.back() == '/') continue;
        result += c;
    }

    // Remove trailing slash unless root
    if (result.size() > 1 && result.back() == '/') {
        result.pop_back();
    }

    return result;
}

std::string GetDirectory(std::string_view path) noexcept {
    auto norm = Normalize(path);
    size_t pos = norm.find_last_of('/');
    if (pos == std::string::npos) return ".";
    if (pos == 0) return "/";
    return norm.substr(0, pos);
}

std::string GetFilename(std::string_view path) noexcept {
    auto norm = Normalize(path);
    size_t pos = norm.find_last_of('/');
    if (pos == std::string::npos) return std::string(norm);
    return norm.substr(pos + 1);
}

std::string GetStem(std::string_view path) noexcept {
    auto filename = GetFilename(path);
    size_t pos = filename.find_last_of('.');
    if (pos == std::string::npos) return std::string(filename);
    return filename.substr(0, pos);
}

std::string GetExtension(std::string_view path) noexcept {
    auto filename = GetFilename(path);
    size_t pos = filename.find_last_of('.');
    if (pos == std::string::npos) return "";
    return filename.substr(pos + 1);
}

bool IsAbsolute(std::string_view path) noexcept {
    if (path.size() >= 2 && std::isalpha(path[0]) && path[1] == ':') return true; // Windows
    if (path.size() >= 1 && path[0] == '/') return true; // Unix
    return false;
}

std::string MakeRelative(std::string_view from, std::string_view to) noexcept {
    // Simplified - use filesystem for real implementation
    return std::string(to);
}

} // namespace path

bool MatchGlob(std::string_view str, std::string_view pattern) noexcept {
    // Simple glob: * matches any chars, ? matches single char
    size_t s = 0, p = 0;
    size_t star = std::string_view::npos;
    size_t match = 0;

    while (s < str.size()) {
        if (p < pattern.size() && (pattern[p] == str[s] || pattern[p] == '?')) {
            ++s; ++p;
        } else if (p < pattern.size() && pattern[p] == '*') {
            star = p;
            match = s;
            ++p;
        } else if (star != std::string_view::npos) {
            p = star + 1;
            match++;
            s = match;
        } else {
            return false;
        }
    }

    while (p < pattern.size() && pattern[p] == '*') ++p;
    return p == pattern.size();
}

bool MatchRegex(std::string_view str, std::string_view pattern) noexcept {
    try {
        std::regex re(pattern.data());
        return std::regex_match(str.data(), str.data() + str.size(), re);
    } catch (...) {
        return false;
    }
}

} // namespace sixm