#include <sixm/json.hpp>
#include <sixm/fs.hpp>
#include <fstream>

namespace sixm {

Result<void> JsonValue::WriteToFile(std::string_view path, bool pretty) const noexcept {
    auto str = ToString(pretty);
    return fs::WriteFile(path, str);
}

Result<JsonValue> JsonValue::Parse(std::string_view str) noexcept {
    rapidjson::Document doc;
    doc.Parse(str.data(), str.size());
    if (doc.HasParseError()) {
        return ErrorCode::SerializationError;
    }
    JsonValue result;
    result.doc_.CopyFrom(doc, result.doc_.GetAllocator());
    result.root_ = &result.doc_;
    return result;
}

Result<JsonValue> JsonValue::ParseFile(std::string_view path) noexcept {
    auto content = fs::ReadFile(path);
    if (!content) return content.error();
    return Parse(*content);
}

// -----------------------------------------------------------------------------
// JsonSchema
// -----------------------------------------------------------------------------
Result<void> JsonSchema::Validate(const JsonValue& value) const noexcept {
    // TODO: Implement JSON Schema validation using rapidjson-schema or similar
    return Success();
}

JsonSchema JsonSchema::FromFile(std::string_view path) {
    auto json = JsonValue::ParseFile(path);
    if (!json) return JsonSchema(JsonValue());
    return JsonSchema(std::move(*json));
}

} // namespace sixm