#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/json.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <optional>
#include <vector>
#include <filesystem>

namespace sixm {

// -----------------------------------------------------------------------------
// Configuration System (TOML-like, JSON-backed)
// Mirrors FiveM's convars + server.cfg but structured
// -----------------------------------------------------------------------------

class SIXM_SHARED_API ConfigValue {
    using Variant = std::variant<
        std::monostate,          // null
        bool,
        int64,
        double,
        std::string,
        std::vector<ConfigValue>,
        std::unordered_map<std::string, ConfigValue>
    >;

    Variant value_;

public:
    ConfigValue() noexcept = default;
    ConfigValue(std::nullptr_t) noexcept : value_(std::monostate{}) {}
    ConfigValue(bool v) noexcept : value_(v) {}
    ConfigValue(int64 v) noexcept : value_(v) {}
    ConfigValue(double v) noexcept : value_(v) {}
    ConfigValue(std::string_view v) : value_(std::string(v)) {}
    ConfigValue(const char* v) : value_(std::string(v)) {}
    ConfigValue(std::vector<ConfigValue>&& v) noexcept : value_(std::move(v)) {}
    ConfigValue(std::unordered_map<std::string, ConfigValue>&& v) noexcept : value_(std::move(v)) {}

    // Type checks
    [[nodiscard]] bool IsNull() const noexcept { return std::holds_alternative<std::monostate>(value_); }
    [[nodiscard]] bool IsBool() const noexcept { return std::holds_alternative<bool>(value_); }
    [[nodiscard]] bool IsInt() const noexcept { return std::holds_alternative<int64>(value_); }
    [[nodiscard]] bool IsFloat() const noexcept { return std::holds_alternative<double>(value_); }
    [[nodiscard]] bool IsString() const noexcept { return std::holds_alternative<std::string>(value_); }
    [[nodiscard]] bool IsArray() const noexcept { return std::holds_alternative<std::vector<ConfigValue>>(value_); }
    [[nodiscard]] bool IsObject() const noexcept { return std::holds_alternative<std::unordered_map<std::string, ConfigValue>>(value_); }

    // Getters with defaults
    [[nodiscard]] bool AsBool(bool def = false) const noexcept {
        return IsBool() ? std::get<bool>(value_) : def;
    }
    [[nodiscard]] int64 AsInt(int64 def = 0) const noexcept {
        return IsInt() ? std::get<int64>(value_) : def;
    }
    [[nodiscard]] double AsFloat(double def = 0.0) const noexcept {
        return IsFloat() ? std::get<double>(value_) : def;
    }
    [[nodiscard]] std::string AsString(std::string_view def = "") const noexcept {
        return IsString() ? std::get<std::string>(value_) : std::string(def);
    }
    [[nodiscard]] const std::vector<ConfigValue>& AsArray() const noexcept {
        static const std::vector<ConfigValue> empty;
        return IsArray() ? std::get<std::vector<ConfigValue>>(value_) : empty;
    }
    [[nodiscard]] const std::unordered_map<std::string, ConfigValue>& AsObject() const noexcept {
        static const std::unordered_map<std::string, ConfigValue> empty;
        return IsObject() ? std::get<std::unordered_map<std::string, ConfigValue>>(value_) : empty;
    }

    // Object access
    [[nodiscard]] ConfigValue operator[](std::string_view key) const noexcept {
        if (IsObject()) {
            auto it = std::get<std::unordered_map<std::string, ConfigValue>>(value_).find(key);
            if (it != std::get<std::unordered_map<std::string, ConfigValue>>(value_).end()) {
                return it->second;
            }
        }
        return ConfigValue();
    }

    [[nodiscard]] ConfigValue& operator[](std::string_view key) noexcept {
        if (!IsObject()) value_ = std::unordered_map<std::string, ConfigValue>{};
        return std::get<std::unordered_map<std::string, ConfigValue>>(value_)[std::string(key)];
    }

    [[nodiscard]] size_t Size() const noexcept {
        if (IsArray()) return std::get<std::vector<ConfigValue>>(value_).size();
        if (IsObject()) return std::get<std::unordered_map<std::string, ConfigValue>>(value_).size();
        return 0;
    }

    // JSON conversion
    [[nodiscard]] JsonValue ToJson() const noexcept;
    static ConfigValue FromJson(const JsonValue& json) noexcept;
};

// -----------------------------------------------------------------------------
// Config Document (Root)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API Config {
    ConfigValue root_;
    std::filesystem::path file_path_;
    bool dirty_ = false;

public:
    Config() = default;
    explicit Config(std::filesystem::path path) : file_path_(std::move(path)) {}

    // Load/Save
    [[nodiscard]] Result<void> Load(std::filesystem::path path = {});
    [[nodiscard]] Result<void> Save(std::filesystem::path path = {}) const;

    // Access
    [[nodiscard]] const ConfigValue& Root() const noexcept { return root_; }
    [[nodiscard]] ConfigValue& Root() noexcept { dirty_ = true; return root_; }

    [[nodiscard]] ConfigValue Get(std::string_view path) const noexcept;
    void Set(std::string_view path, ConfigValue value) noexcept;

    // Path-based access (dot notation: "server.port", "resources[0].name")
    [[nodiscard]] ConfigValue operator[](std::string_view path) const noexcept { return Get(path); }
    [[nodiscard]] ConfigValue& At(std::string_view path) noexcept { return const_cast<ConfigValue&>(const_cast<const Config*>(this)->Get(path)); }

    [[nodiscard]] bool Has(std::string_view path) const noexcept { return !Get(path).IsNull(); }
    [[nodiscard]] bool Dirty() const noexcept { return dirty_; }
    [[nodiscard]] const std::filesystem::path& Path() const noexcept { return file_path_; }

    // Merge another config (for overrides)
    void Merge(const Config& other) noexcept;

    // Watch for changes (hot-reload)
    using ChangeCallback = void(*)(std::string_view path, const ConfigValue& old_val, const ConfigValue& new_val);
    void Watch(std::string_view path, ChangeCallback cb) noexcept;
};

// -----------------------------------------------------------------------------
// Convar System (FiveM-style live convars)
// -----------------------------------------------------------------------------
enum class ConvarFlags : uint32 {
    None            = 0,
    Archived        = 1 << 0,  // Save to config
    ServerInfo      = 1 << 1,  // Show in server info
    Replicated      = 1 << 2,  // Replicate to clients
    ChangeCallback  = 1 << 3,  // Has change callback
    ReadOnly        = 1 << 4,  // Cannot be changed at runtime
    Cheat           = 1 << 5,  // Requires sv_cheats
    Internal        = 1 << 6,  // Internal use only
};

SIXM_DECLARE_FLAGS(ConvarFlags)

class SIXM_SHARED_API Convar {
    std::string name_;
    ConfigValue value_;
    ConfigValue default_value_;
    std::string description_;
    ConvarFlags flags_;
    std::function<void(const ConfigValue&, const ConfigValue&)> change_callback_;

public:
    Convar(std::string_view name, ConfigValue default_val, std::string_view desc = "", ConvarFlags flags = ConvarFlags::None);

    [[nodiscard]] const std::string& Name() const noexcept { return name_; }
    [[nodiscard]] const ConfigValue& Value() const noexcept { return value_; }
    [[nodiscard]] const ConfigValue& DefaultValue() const noexcept { return default_value_; }
    [[nodiscard]] const std::string& Description() const noexcept { return description_; }
    [[nodiscard]] ConvarFlags Flags() const noexcept { return flags_; }

    void SetValue(ConfigValue new_val) noexcept;
    void Reset() noexcept { SetValue(default_value_); }

    void SetChangeCallback(std::function<void(const ConfigValue&, const ConfigValue&)> cb) noexcept {
        change_callback_ = std::move(cb);
        flags_ |= ConvarFlags::ChangeCallback;
    }
};

class SIXM_SHARED_API ConvarManager {
    std::unordered_map<std::string, std::unique_ptr<Convar>> convars_;
    std::mutex mutex_;

public:
    static ConvarManager& Instance() noexcept;

    Convar* Register(std::string_view name, ConfigValue default_val, std::string_view desc = "", ConvarFlags flags = ConvarFlags::None);
    Convar* Find(std::string_view name) noexcept;
    const Convar* Find(std::string_view name) const noexcept;

    void Unregister(std::string_view name) noexcept;

    // Execute command string: "set convar value"
    Result<void> Execute(std::string_view command) noexcept;

    // Iterate all
    template<typename F>
    void ForEach(F&& f) const {
        for (const auto& [name, convar] : convars_) {
            f(*convar);
        }
    }
};

// -----------------------------------------------------------------------------
// Convar Macros
// -----------------------------------------------------------------------------
#define SIXM_CONVAR(name, default_val, desc, flags) \
    namespace { \
        struct ConvarRegistrar_##name { \
            ConvarRegistrar_##name() { \
                sixm::ConvarManager::Instance().Register(#name, default_val, desc, flags); \
            } \
        } registrar_##name; \
    }

} // namespace sixm