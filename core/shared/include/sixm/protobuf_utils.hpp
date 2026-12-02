#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/result.hpp>
#include <google/protobuf/message.h>
#include <google/protobuf/util/json_util.h>
#include <string>
#include <string_view>
#include <vector>

namespace sixm {

// -----------------------------------------------------------------------------
// Protobuf Utilities (Serialization, Networking, Config)
// -----------------------------------------------------------------------------

// Serialize to binary
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> SerializeToBinary(const google::protobuf::Message& msg) noexcept;

// Serialize to JSON
[[nodiscard]] SIXM_SHARED_API Result<std::string> SerializeToJson(const google::protobuf::Message& msg, bool pretty = false) noexcept;

// Serialize to JSON (preserving proto field names)
[[nodiscard]] SIXM_SHARED_API Result<std::string> SerializeToJsonPreservingNames(const google::protobuf::Message& msg) noexcept;

// Deserialize from binary
template<typename T>
[[nodiscard]] Result<T> DeserializeFromBinary(std::string_view data) noexcept {
    T msg;
    if (!msg.ParseFromArray(data.data(), static_cast<int>(data.size()))) {
        return ErrorCode::SerializationError;
    }
    return msg;
}

template<typename T>
[[nodiscard]] Result<T> DeserializeFromBinary(const uint8* data, size_t size) noexcept {
    return DeserializeFromBinary<T>(std::string_view(reinterpret_cast<const char*>(data), size));
}

// Deserialize from JSON
template<typename T>
[[nodiscard]] Result<T> DeserializeFromJson(std::string_view json) noexcept {
    T msg;
    google::protobuf::util::JsonParseOptions options;
    options.ignore_unknown_fields = true;
    auto status = google::protobuf::util::JsonStringToMessage(json.data(), &msg, options);
    if (!status.ok()) {
        return ErrorCode::SerializationError;
    }
    return msg;
}

// -----------------------------------------------------------------------------
// Length-Prefixed Framing (for networking)
// -----------------------------------------------------------------------------
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> EncodeLengthPrefixed(const google::protobuf::Message& msg) noexcept;

template<typename T>
[[nodiscard]] Result<T> DecodeLengthPrefixed(std::string_view data, size_t& consumed) noexcept {
    if (data.size() < 4) return ErrorCode::SerializationError;

    uint32 len = *reinterpret_cast<const uint32*>(data.data());
    if (len > 16 * 1024 * 1024) return ErrorCode::SerializationError; // 16MB max

    if (data.size() < 4 + len) return ErrorCode::SerializationError;

    consumed = 4 + len;
    return DeserializeFromBinary<T>(data.substr(4, len));
}

// -----------------------------------------------------------------------------
// Delta Compression (State Bags, Entity Sync)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API DeltaEncoder {
public:
    virtual ~DeltaEncoder() = default;
    virtual Result<std::vector<uint8>> Encode(const google::protobuf::Message& old_state, const google::protobuf::Message& new_state) = 0;
    virtual Result<void> Decode(const google::protobuf::Message& base, std::string_view delta, google::protobuf::Message& out) = 0;
};

// Simple field-mask delta encoder
class SIXM_SHARED_API FieldMaskDeltaEncoder : public DeltaEncoder {
    Result<std::vector<uint8>> Encode(const google::protobuf::Message& old_state, const google::protobuf::Message& new_state) override;
    Result<void> Decode(const google::protobuf::Message& base, std::string_view delta, google::protobuf::Message& out) override;
};

// -----------------------------------------------------------------------------
// Protobuf Reflection Helpers
// -----------------------------------------------------------------------------
namespace protobuf {

// Get field by name (runtime)
[[nodiscard]] const google::protobuf::FieldDescriptor* FindField(const google::protobuf::Message& msg, std::string_view name) noexcept;

// Set field by name (runtime)
[[nodiscard]] Result<void> SetField(google::protobuf::Message& msg, std::string_view name, const JsonValue& value) noexcept;

// Get field by name (runtime)
[[nodiscard]] Result<JsonValue> GetField(const google::protobuf::Message& msg, std::string_view name) noexcept;

// Iterate all fields
using FieldVisitor = std::function<void(const google::protobuf::FieldDescriptor*, const google::protobuf::Reflection*, const google::protobuf::Message&)>;
void ForEachField(const google::protobuf::Message& msg, FieldVisitor visitor) noexcept;

// Copy matching fields between messages (for partial updates)
void CopyMatchingFields(const google::protobuf::Message& from, google::protobuf::Message& to) noexcept;

} // namespace protobuf

// -----------------------------------------------------------------------------
// Network Message Base
// -----------------------------------------------------------------------------
class SIXM_SHARED_API NetMessage {
public:
    virtual ~NetMessage() = default;
    virtual [[nodiscard]] uint16 GetMessageType() const noexcept = 0;
    virtual [[nodiscard]] std::string GetMessageName() const noexcept = 0;
    virtual [[nodiscard]] Result<std::vector<uint8>> Serialize() const noexcept = 0;
    virtual [[nodiscard]] Result<void> Deserialize(std::string_view data) noexcept = 0;
};

// Message Registry (Type -> Factory)
class SIXM_SHARED_API MessageRegistry {
    std::unordered_map<uint16, std::function<std::unique_ptr<NetMessage>()>> factories_;
    std::unordered_map<std::string, uint16> name_to_type_;

public:
    static MessageRegistry& Instance() noexcept;

    void Register(uint16 type, std::string_view name, std::function<std::unique_ptr<NetMessage>()> factory) noexcept;
    [[nodiscard]] std::unique_ptr<NetMessage> Create(uint16 type) const noexcept;
    [[nodiscard]] std::unique_ptr<NetMessage> CreateByName(std::string_view name) const noexcept;
    [[nodiscard]] uint16 GetType(std::string_view name) const noexcept;
    [[nodiscard]] std::string_view GetName(uint16 type) const noexcept;
};

// Macro for message registration
#define SIXM_REGISTER_NET_MESSAGE(Type, TypeID, Name) \
    namespace { \
        struct NetMessageRegistrar_##Type { \
            NetMessageRegistrar_##Type() { \
                sixm::MessageRegistry::Instance().Register( \
                    TypeID, Name, []() { return std::make_unique<Type>(); }); \
            } \
        } registrar_##Type; \
    }

} // namespace sixm