#include <sixm/protobuf_utils.hpp>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>
#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/util/json_util.h>

namespace sixm {

Result<std::vector<uint8>> SerializeToBinary(const google::protobuf::Message& msg) noexcept {
    size_t size = msg.ByteSizeLong();
    std::vector<uint8> buffer(size);

    google::protobuf::io::ArrayOutputStream aos(buffer.data(), static_cast<int>(size));
    google::protobuf::io::CodedOutputStream cos(&aos);

    if (!msg.SerializeWithCachedSizes(&cos)) {
        return ErrorCode::SerializationError;
    }

    if (cos.HadError()) {
        return ErrorCode::SerializationError;
    }

    return buffer;
}

Result<std::string> SerializeToJson(const google::protobuf::Message& msg, bool pretty) noexcept {
    std::string json;
    google::protobuf::util::JsonPrintOptions options;
    options.add_whitespace = pretty;
    options.always_print_primitive_fields = true;
    options.preserve_proto_field_names = false;

    auto status = google::protobuf::util::MessageToJsonString(msg, &json, options);
    if (!status.ok()) {
        return ErrorCode::SerializationError;
    }
    return json;
}

Result<std::string> SerializeToJsonPreservingNames(const google::protobuf::Message& msg) noexcept {
    std::string json;
    google::protobuf::util::JsonPrintOptions options;
    options.add_whitespace = true;
    options.always_print_primitive_fields = true;
    options.preserve_proto_field_names = true;

    auto status = google::protobuf::util::MessageToJsonString(msg, &json, options);
    if (!status.ok()) {
        return ErrorCode::SerializationError;
    }
    return json;
}

Result<std::vector<uint8>> EncodeLengthPrefixed(const google::protobuf::Message& msg) noexcept {
    auto binary = SerializeToBinary(msg);
    if (!binary) return binary.error();

    std::vector<uint8> result(4 + binary->size());
    uint32 len = static_cast<uint32>(binary->size());
    std::memcpy(result.data(), &len, 4);
    std::memcpy(result.data() + 4, binary->data(), binary->size());
    return result;
}

// -----------------------------------------------------------------------------
// FieldMaskDeltaEncoder
// -----------------------------------------------------------------------------
Result<std::vector<uint8>> FieldMaskDeltaEncoder::Encode(
    const google::protobuf::Message& old_state,
    const google::protobuf::Message& new_state) {

    // Simple implementation: serialize new state with field mask
    // TODO: Implement proper field mask delta encoding
    return SerializeToBinary(new_state);
}

Result<void> FieldMaskDeltaEncoder::Decode(
    const google::protobuf::Message& base,
    std::string_view delta,
    google::protobuf::Message& out) {

    // Simple implementation: just parse delta as full message
    // TODO: Implement proper field mask delta decoding
    return DeserializeFromBinary(delta, out);
}

// -----------------------------------------------------------------------------
// Protobuf Reflection Helpers
// -----------------------------------------------------------------------------
const google::protobuf::FieldDescriptor* protobuf::FindField(
    const google::protobuf::Message& msg, std::string_view name) noexcept {

    const auto* descriptor = msg.GetDescriptor();
    const auto* reflection = msg.GetReflection();
    return descriptor->FindFieldByName(std::string(name));
}

Result<void> protobuf::SetField(
    google::protobuf::Message& msg, std::string_view name, const JsonValue& value) noexcept {

    const auto* field = FindField(msg, name);
    if (!field) return ErrorCode::NotFound;

    auto* reflection = msg.GetReflection();

    switch (field->type()) {
        case google::protobuf::FieldDescriptor::TYPE_BOOL:
            reflection->SetBool(&msg, field, value.GetBool());
            break;
        case google::protobuf::FieldDescriptor::TYPE_INT32:
        case google::protobuf::FieldDescriptor::TYPE_SINT32:
        case google::protobuf::FieldDescriptor::TYPE_SFIXED32:
            reflection->SetInt32(&msg, field, static_cast<int32>(value.GetInt64()));
            break;
        case google::protobuf::FieldDescriptor::TYPE_INT64:
        case google::protobuf::FieldDescriptor::TYPE_SINT64:
        case google::protobuf::FieldDescriptor::TYPE_SFIXED64:
            reflection->SetInt64(&msg, field, value.GetInt64());
            break;
        case google::protobuf::FieldDescriptor::TYPE_UINT32:
        case google::protobuf::FieldDescriptor::TYPE_FIXED32:
            reflection->SetUInt32(&msg, field, static_cast<uint32>(value.GetUint64()));
            break;
        case google::protobuf::FieldDescriptor::TYPE_UINT64:
        case google::protobuf::FieldDescriptor::TYPE_FIXED64:
            reflection->SetUInt64(&msg, field, value.GetUint64());
            break;
        case google::protobuf::FieldDescriptor::TYPE_FLOAT:
            reflection->SetFloat(&msg, field, static_cast<float>(value.GetDouble()));
            break;
        case google::protobuf::FieldDescriptor::TYPE_DOUBLE:
            reflection->SetDouble(&msg, field, value.GetDouble());
            break;
        case google::protobuf::FieldDescriptor::TYPE_STRING:
            reflection->SetString(&msg, field, value.GetString());
            break;
        default:
            return ErrorCode::InvalidArgument;
    }

    return Success();
}

Result<JsonValue> protobuf::GetField(
    const google::protobuf::Message& msg, std::string_view name) noexcept {

    const auto* field = FindField(msg, name);
    if (!field) return ErrorCode::NotFound;

    const auto* reflection = msg.GetReflection();
    JsonValue result;

    switch (field->type()) {
        case google::protobuf::FieldDescriptor::TYPE_BOOL:
            result.SetBool(reflection->GetBool(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_INT32:
        case google::protobuf::FieldDescriptor::TYPE_SINT32:
        case google::protobuf::FieldDescriptor::TYPE_SFIXED32:
            result.SetInt64(reflection->GetInt32(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_INT64:
        case google::protobuf::FieldDescriptor::TYPE_SINT64:
        case google::protobuf::FieldDescriptor::TYPE_SFIXED64:
            result.SetInt64(reflection->GetInt64(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_UINT32:
        case google::protobuf::FieldDescriptor::TYPE_FIXED32:
            result.SetUint64(reflection->GetUInt32(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_UINT64:
        case google::protobuf::FieldDescriptor::TYPE_FIXED64:
            result.SetUint64(reflection->GetUInt64(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_FLOAT:
            result.SetDouble(reflection->GetFloat(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_DOUBLE:
            result.SetDouble(reflection->GetDouble(msg, field));
            break;
        case google::protobuf::FieldDescriptor::TYPE_STRING:
            result.SetString(reflection->GetString(msg, field));
            break;
        default:
            return ErrorCode::InvalidArgument;
    }

    return result;
}

void protobuf::ForEachField(
    const google::protobuf::Message& msg, FieldVisitor visitor) noexcept {

    const auto* descriptor = msg.GetDescriptor();
    const auto* reflection = msg.GetReflection();

    for (int i = 0; i < descriptor->field_count(); ++i) {
        const auto* field = descriptor->field(i);
        visitor(field, reflection, msg);
    }
}

void protobuf::CopyMatchingFields(
    const google::protobuf::Message& from, google::protobuf::Message& to) noexcept {

    const auto* from_desc = from.GetDescriptor();
    const auto* to_desc = to.GetDescriptor();
    const auto* from_refl = from.GetReflection();
    auto* to_refl = to.GetReflection();

    for (int i = 0; i < from_desc->field_count(); ++i) {
        const auto* field = from_desc->field(i);
        const auto* to_field = to_desc->FindFieldByName(field->name());
        if (!to_field || to_field->type() != field->type()) continue;

        if (from_refl->HasField(from, field)) {
            // Copy field value
            switch (field->type()) {
                case google::protobuf::FieldDescriptor::TYPE_BOOL:
                    to_refl->SetBool(&to, to_field, from_refl->GetBool(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_INT32:
                case google::protobuf::FieldDescriptor::TYPE_SINT32:
                case google::protobuf::FieldDescriptor::TYPE_SFIXED32:
                    to_refl->SetInt32(&to, to_field, from_refl->GetInt32(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_INT64:
                case google::protobuf::FieldDescriptor::TYPE_SINT64:
                case google::protobuf::FieldDescriptor::TYPE_SFIXED64:
                    to_refl->SetInt64(&to, to_field, from_refl->GetInt64(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_UINT32:
                case google::protobuf::FieldDescriptor::TYPE_FIXED32:
                    to_refl->SetUInt32(&to, to_field, from_refl->GetUInt32(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_UINT64:
                case google::protobuf::FieldDescriptor::TYPE_FIXED64:
                    to_refl->SetUInt64(&to, to_field, from_refl->GetUInt64(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_FLOAT:
                    to_refl->SetFloat(&to, to_field, from_refl->GetFloat(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_DOUBLE:
                    to_refl->SetDouble(&to, to_field, from_refl->GetDouble(from, field));
                    break;
                case google::protobuf::FieldDescriptor::TYPE_STRING:
                    to_refl->SetString(&to, to_field, from_refl->GetString(from, field));
                    break;
                default:
                    break;
            }
        }
    }
}

// -----------------------------------------------------------------------------
// MessageRegistry
// -----------------------------------------------------------------------------
MessageRegistry& MessageRegistry::Instance() noexcept {
    static MessageRegistry instance;
    return instance;
}

void MessageRegistry::Register(
    uint16 type, std::string_view name,
    std::function<std::unique_ptr<NetMessage>()> factory) noexcept {

    factories_[type] = std::move(factory);
    name_to_type_[std::string(name)] = type;
}

std::unique_ptr<NetMessage> MessageRegistry::Create(uint16 type) const noexcept {
    auto it = factories_.find(type);
    if (it != factories_.end()) return it->second();
    return nullptr;
}

std::unique_ptr<NetMessage> MessageRegistry::CreateByName(std::string_view name) const noexcept {
    auto it = name_to_type_.find(name);
    if (it != name_to_type_.end()) return Create(it->second);
    return nullptr;
}

uint16 MessageRegistry::GetType(std::string_view name) const noexcept {
    auto it = name_to_type_.find(name);
    return it != name_to_type_.end() ? it->second : 0;
}

std::string_view MessageRegistry::GetName(uint16 type) const noexcept {
    for (auto& [name, t] : name_to_type_) {
        if (t == type) return name;
    }
    return "";
}

} // namespace sixm