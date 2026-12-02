#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/result.hpp>
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/error/en.h>
#include <rapidjson/filereadstream.h>
#include <rapidjson/filewritestream.h>
#include <rapidjson/prettywriter.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
#include <unordered_map>
#include <optional>
#include <filesystem>

namespace sixm {

// -----------------------------------------------------------------------------
// JSON Value Wrapper (Type-Safe, RapidJSON-backed)
// Mirrors FiveM's json.hpp but modern C++
// -----------------------------------------------------------------------------
class SIXM_SHARED_API JsonValue {
    rapidjson::Document doc_;
    rapidjson::Value* root_;

    // Non-owning constructor for sub-values
    JsonValue(rapidjson::Value* val, rapidjson::Document* doc) noexcept : root_(val) {
        // We don't own the document
    }

public:
    JsonValue() noexcept : root_(&doc_) { root_->SetObject(); }
    JsonValue(std::nullptr_t) noexcept : root_(&doc_) { root_->SetNull(); }
    JsonValue(bool v) noexcept : root_(&doc_) { root_->SetBool(v); }
    JsonValue(int64 v) noexcept : root_(&doc_) { root_->SetInt64(v); }
    JsonValue(uint64 v) noexcept : root_(&doc_) { root_->SetUint64(v); }
    JsonValue(double v) noexcept : root_(&doc_) { root_->SetDouble(v); }
    JsonValue(std::string_view v) noexcept : root_(&doc_) { root_->SetString(v.data(), v.size(), doc_.GetAllocator()); }
    JsonValue(const char* v) noexcept : root_(&doc_) { root_->SetString(v, doc_.GetAllocator()); }

    // Copy/Move
    JsonValue(const JsonValue& other) : root_(&doc_) { CopyFrom(other.root_, other.doc_); }
    JsonValue(JsonValue&& other) noexcept : doc_(std::move(other.doc_)), root_(&doc_) {}
    JsonValue& operator=(const JsonValue& other) { if (this != &other) { doc_.SetObject(); CopyFrom(other.root_, other.doc_); } return *this; }
    JsonValue& operator=(JsonValue&& other) noexcept { doc_ = std::move(other.doc_); root_ = &doc_; return *this; }

    // Type queries
    [[nodiscard]] bool IsNull() const noexcept { return root_->IsNull(); }
    [[nodiscard]] bool IsBool() const noexcept { return root_->IsBool(); }
    [[nodiscard]] bool IsInt() const noexcept { return root_->IsInt(); }
    [[nodiscard]] bool IsUint() const noexcept { return root_->IsUint(); }
    [[nodiscard]] bool IsInt64() const noexcept { return root_->IsInt64(); }
    [[nodiscard]] bool IsUint64() const noexcept { return root_->IsUint64(); }
    [[nodiscard]] bool IsDouble() const noexcept { return root_->IsDouble(); }
    [[nodiscard]] bool IsNumber() const noexcept { return root_->IsNumber(); }
    [[nodiscard]] bool IsString() const noexcept { return root_->IsString(); }
    [[nodiscard]] bool IsArray() const noexcept { return root_->IsArray(); }
    [[nodiscard]] bool IsObject() const noexcept { return root_->IsObject(); }

    // Getters with defaults
    [[nodiscard]] bool GetBool(bool def = false) const noexcept { return root_->IsBool() ? root_->GetBool() : def; }
    [[nodiscard]] int64 GetInt64(int64 def = 0) const noexcept { return root_->IsInt64() ? root_->GetInt64() : def; }
    [[nodiscard]] uint64 GetUint64(uint64 def = 0) const noexcept { return root_->IsUint64() ? root_->GetUint64() : def; }
    [[nodiscard]] double GetDouble(double def = 0.0) const noexcept { return root_->IsDouble() ? root_->GetDouble() : def; }
    [[nodiscard]] std::string GetString(std::string_view def = "") const noexcept { return root_->IsString() ? root_->GetString() : std::string(def); }

    // Array access
    [[nodiscard]] size_t Size() const noexcept { return root_->IsArray() ? root_->Size() : 0; }
    [[nodiscard]] JsonValue operator[](size_t index) const noexcept {
        if (root_->IsArray() && index < root_->Size()) {
            return JsonValue(&(*root_)[index], const_cast<rapidjson::Document*>(&doc_));
        }
        return JsonValue(nullptr);
    }

    // Object access
    [[nodiscard]] bool HasMember(std::string_view key) const noexcept {
        return root_->IsObject() && root_->HasMember(key.data());
    }
    [[nodiscard]] JsonValue operator[](std::string_view key) const noexcept {
        if (root_->IsObject()) {
            auto it = root_->FindMember(key.data());
            if (it != root_->MemberEnd()) {
                return JsonValue(&it->value, const_cast<rapidjson::Document*>(&doc_));
            }
        }
        return JsonValue(nullptr);
    }
    [[nodiscard]] JsonValue& At(std::string_view key) noexcept {
        if (!root_->IsObject()) root_->SetObject();
        return *new (&const_cast<JsonValue&>(operator[](key))) JsonValue(&(*root_)[key.data()], &doc_);
    }

    // Iteration
    class Iterator {
        rapidjson::Value::ConstMemberIterator it_;
    public:
        Iterator(rapidjson::Value::ConstMemberIterator it) : it_(it) {}
        [[nodiscard]] std::string_view Key() const noexcept { return it_->name.GetString(); }
        [[nodiscard]] JsonValue Value() const noexcept { return JsonValue(const_cast<rapidjson::Value*>(&it_->value), nullptr); }
        Iterator& operator++() { ++it_; return *this; }
        [[nodiscard]] bool operator!=(const Iterator& other) const { return it_ != other.it_; }
    };

    [[nodiscard]] Iterator begin() const noexcept { return Iterator(root_->MemberBegin()); }
    [[nodiscard]] Iterator end() const noexcept { return Iterator(root_->MemberEnd()); }

    // Array iteration
    class ArrayIterator {
        rapidjson::Value::ConstValueIterator it_;
    public:
        ArrayIterator(rapidjson::Value::ConstValueIterator it) : it_(it) {}
        [[nodiscard]] JsonValue operator*() const noexcept { return JsonValue(const_cast<rapidjson::Value*>(&*it_), nullptr); }
        ArrayIterator& operator++() { ++it_; return *this; }
        [[nodiscard]] bool operator!=(const ArrayIterator& other) const { return it_ != other.it_; }
    };

    [[nodiscard]] ArrayIterator ArrayBegin() const noexcept { return ArrayIterator(root_->Begin()); }
    [[nodiscard]] ArrayIterator ArrayEnd() const noexcept { return ArrayIterator(root_->End()); }

    // Modification
    void SetNull() noexcept { root_->SetNull(); }
    void SetBool(bool v) noexcept { root_->SetBool(v); }
    void SetInt64(int64 v) noexcept { root_->SetInt64(v); }
    void SetUint64(uint64 v) noexcept { root_->SetUint64(v); }
    void SetDouble(double v) noexcept { root_->SetDouble(v); }
    void SetString(std::string_view v) noexcept { root_->SetString(v.data(), v.size(), doc_.GetAllocator()); }

    JsonValue& PushBack(JsonValue&& value) noexcept {
        if (!root_->IsArray()) root_->SetArray();
        root_->PushBack(std::move(*value.root_), doc_.GetAllocator());
        return *this;
    }

    JsonValue& AddMember(std::string_view key, JsonValue&& value) noexcept {
        if (!root_->IsObject()) root_->SetObject();
        rapidjson::Value k(key.data(), key.size(), doc_.GetAllocator());
        root_->AddMember(k, std::move(*value.root_), doc_.GetAllocator());
        return *this;
    }

    void RemoveMember(std::string_view key) noexcept {
        if (root_->IsObject()) root_->RemoveMember(key.data());
    }

    // Serialization
    [[nodiscard]] std::string ToString(bool pretty = false) const noexcept {
        rapidjson::StringBuffer buffer;
        if (pretty) {
            rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
            root_->Accept(writer);
        } else {
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            root_->Accept(writer);
        }
        return buffer.GetString();
    }

    [[nodiscard]] Result<void> WriteToFile(std::string_view path, bool pretty = false) const noexcept;

    // Parsing
    [[nodiscard]] static Result<JsonValue> Parse(std::string_view str) noexcept;
    [[nodiscard]] static Result<JsonValue> ParseFile(std::string_view path) noexcept;

    // Access to underlying RapidJSON (advanced)
    [[nodiscard]] rapidjson::Value* GetRaw() noexcept { return root_; }
    [[nodiscard]] const rapidjson::Value* GetRaw() const noexcept { return root_; }
    [[nodiscard]] rapidjson::Document& GetDocument() noexcept { return doc_; }

private:
    void CopyFrom(const rapidjson::Value* src, const rapidjson::Document& src_doc) {
        root_->CopyFrom(*src, doc_.GetAllocator());
    }
};

// -----------------------------------------------------------------------------
// JSON Schema Validation (for resource manifests, etc.)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API JsonSchema {
    JsonValue schema_;

public:
    explicit JsonSchema(JsonValue schema) : schema_(std::move(schema)) {}

    [[nodiscard]] Result<void> Validate(const JsonValue& value) const noexcept;
    [[nodiscard]] static JsonSchema FromFile(std::string_view path);
};

// -----------------------------------------------------------------------------
// Convenience Helpers
// -----------------------------------------------------------------------------
namespace json {

inline JsonValue Object() { return JsonValue(); }
inline JsonValue Array() { JsonValue v; v.GetRaw()->SetArray(); return v; }

template<typename... Pairs>
JsonValue MakeObject(Pairs&&... pairs) {
    JsonValue obj;
    (obj.AddMember(std::forward<Pairs>(pairs).first, std::forward<Pairs>(pairs).second), ...);
    return obj;
}

template<typename... Items>
JsonValue MakeArray(Items&&... items) {
    JsonValue arr;
    arr.GetRaw()->SetArray();
    (arr.PushBack(std::forward<Items>(items)), ...);
    return arr;
}

// Pair helper
template<typename K, typename V>
auto Pair(K&& k, V&& v) {
    return std::pair<std::string_view, JsonValue>(std::forward<K>(k), std::forward<V>(v));
}

} // namespace json

} // namespace sixm