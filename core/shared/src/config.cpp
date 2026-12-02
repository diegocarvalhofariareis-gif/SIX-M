#include <sixm/config.hpp>
#include <sixm/json.hpp>
#include <sixm/fs.hpp>
#include <fstream>
#include <sstream>

namespace sixm {

// -----------------------------------------------------------------------------
// ConfigValue JSON Conversion
// -----------------------------------------------------------------------------
JsonValue ConfigValue::ToJson() const noexcept {
    JsonValue json;

    if (IsNull()) {
        json.SetNull();
    } else if (IsBool()) {
        json.SetBool(std::get<bool>(value_));
    } else if (IsInt()) {
        json.SetInt64(std::get<int64>(value_));
    } else if (IsFloat()) {
        json.SetDouble(std::get<double>(value_));
    } else if (IsString()) {
        json.SetString(std::get<std::string>(value_));
    } else if (IsArray()) {
        json.GetRaw()->SetArray();
        for (const auto& item : std::get<std::vector<ConfigValue>>(value_)) {
            json.PushBack(item.ToJson());
        }
    } else if (IsObject()) {
        for (const auto& [key, val] : std::get<std::unordered_map<std::string, ConfigValue>>(value_)) {
            json.AddMember(key, val.ToJson());
        }
    }

    return json;
}

ConfigValue ConfigValue::FromJson(const JsonValue& json) noexcept {
    if (json.IsNull()) return ConfigValue();
    if (json.IsBool()) return ConfigValue(json.GetBool());
    if (json.IsInt64()) return ConfigValue(json.GetInt64());
    if (json.IsUint64()) return ConfigValue(static_cast<int64>(json.GetUint64()));
    if (json.IsDouble()) return ConfigValue(json.GetDouble());
    if (json.IsString()) return ConfigValue(json.GetString());

    if (json.IsArray()) {
        std::vector<ConfigValue> arr;
        for (auto it = json.ArrayBegin(); it != json.ArrayEnd(); ++it) {
            arr.push_back(FromJson(*it));
        }
        return ConfigValue(std::move(arr));
    }

    if (json.IsObject()) {
        std::unordered_map<std::string, ConfigValue> obj;
        for (auto it = json.begin(); it != json.end(); ++it) {
            obj[std::string(it.Key())] = FromJson(it.Value());
        }
        return ConfigValue(std::move(obj));
    }

    return ConfigValue();
}

// -----------------------------------------------------------------------------
// Config Document
// -----------------------------------------------------------------------------
Result<void> Config::Load(std::filesystem::path path) noexcept {
    if (!path.empty()) file_path_ = path;

    auto result = fs::ReadFile(file_path_.string());
    if (!result) return result.error();

    auto json_result = JsonValue::Parse(*result);
    if (!json_result) return json_result.error();

    root_ = ConfigValue::FromJson(*json_result);
    dirty_ = false;
    return Success();
}

Result<void> Config::Save(std::filesystem::path path) const noexcept {
    if (!path.empty()) file_path_ = path;

    auto json = root_.ToJson();
    auto str = json.ToString(true);

    return fs::WriteFile(file_path_.string(), str);
}

ConfigValue Config::Get(std::string_view path) const noexcept {
    // Simple dot-notation path: "section.subsection.key"
    const ConfigValue* current = &root_;

    size_t start = 0;
    while (start < path.size()) {
        size_t end = path.find('.', start);
        if (end == std::string_view::npos) end = path.size();

        std::string_view key = path.substr(start, end - start);

        if (current->IsObject()) {
            auto it = current->AsObject().find(std::string(key));
            if (it != current->AsObject().end()) {
                current = &it->second;
            } else {
                return ConfigValue(); // null
            }
        } else {
            return ConfigValue();
        }

        start = end + 1;
    }

    return *current;
}

void Config::Set(std::string_view path, ConfigValue value) noexcept {
    ConfigValue* current = &root_;

    size_t start = 0;
    std::vector<std::string_view> keys;

    while (start < path.size()) {
        size_t end = path.find('.', start);
        if (end == std::string_view::npos) end = path.size();
        keys.push_back(path.substr(start, end - start));
        start = end + 1;
    }

    for (size_t i = 0; i < keys.size() - 1; ++i) {
        if (!current->IsObject()) {
            *current = ConfigValue(std::unordered_map<std::string, ConfigValue>{});
        }
        auto& obj = std::get<std::unordered_map<std::string, ConfigValue>>(current->value_);
        auto it = obj.find(std::string(keys[i]));
        if (it == obj.end()) {
            it = obj.emplace(std::string(keys[i]), ConfigValue(std::unordered_map<std::string, ConfigValue>{})).first;
        }
        current = &it->second;
    }

    if (!current->IsObject()) {
        *current = ConfigValue(std::unordered_map<std::string, ConfigValue>{});
    }
    std::get<std::unordered_map<std::string, ConfigValue>>(current->value_)[std::string(keys.back())] = std::move(value);
    dirty_ = true;
}

void Config::Merge(const Config& other) noexcept {
    auto merge_values = [&](auto&& self, ConfigValue& target, const ConfigValue& source) -> void {
        if (source.IsObject() && target.IsObject()) {
            auto& tgt_obj = std::get<std::unordered_map<std::string, ConfigValue>>(target.value_);
            const auto& src_obj = std::get<std::unordered_map<std::string, ConfigValue>>(source.value_);
            for (const auto& [key, val] : src_obj) {
                auto it = tgt_obj.find(key);
                if (it != tgt_obj.end()) {
                    self(self, it->second, val);
                } else {
                    tgt_obj[key] = val;
                }
            }
        } else if (!source.IsNull()) {
            target = source;
        }
    };

    merge_values(merge_values, root_, other.root_);
    dirty_ = true;
}

void Config::Watch(std::string_view path, ChangeCallback cb) noexcept {
    // TODO: Implement file watching with inotify/ReadDirectoryChangesW
}

} // namespace sixm