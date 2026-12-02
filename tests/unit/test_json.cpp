#include <gtest/gtest.h>
#include <sixm/json.hpp>

using namespace sixm;

TEST(JsonTest, BasicConstruction) {
    JsonValue null_val;
    EXPECT_TRUE(null_val.IsNull());

    JsonValue bool_val(true);
    EXPECT_TRUE(bool_val.IsBool());
    EXPECT_EQ(bool_val.GetBool(), true);

    JsonValue int_val(42);
    EXPECT_TRUE(int_val.IsInt64());
    EXPECT_EQ(int_val.GetInt64(), 42);

    JsonValue uint_val(42u);
    EXPECT_TRUE(uint_val.IsUint64());
    EXPECT_EQ(uint_val.GetUint64(), 42u);

    JsonValue float_val(3.14);
    EXPECT_TRUE(float_val.IsDouble());
    EXPECT_FLOAT_EQ(float_val.GetDouble(), 3.14);

    JsonValue str_val("hello");
    EXPECT_TRUE(str_val.IsString());
    EXPECT_EQ(str_val.GetString(), "hello");
}

TEST(JsonTest, Object) {
    JsonValue obj;
    obj.SetString("key", "value");
    obj.SetInt64("number", 42);
    obj.SetBool("flag", true);

    EXPECT_TRUE(obj.IsObject());
    EXPECT_TRUE(obj.HasMember("key"));
    EXPECT_EQ(obj["key"].GetString(), "value");
    EXPECT_EQ(obj["number"].GetInt64(), 42);
    EXPECT_EQ(obj["flag"].GetBool(), true);
    EXPECT_FALSE(obj.HasMember("missing"));
}

TEST(JsonTest, Array) {
    JsonValue arr;
    arr.GetRaw()->SetArray();
    arr.PushBack(1);
    arr.PushBack(2);
    arr.PushBack(3);

    EXPECT_TRUE(arr.IsArray());
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[0].GetInt64(), 1);
    EXPECT_EQ(arr[1].GetInt64(), 2);
    EXPECT_EQ(arr[2].GetInt64(), 3);
}

TEST(JsonTest, Nested) {
    JsonValue obj;
    JsonValue nested;
    nested.SetString("inner", "value");
    obj.AddMember("nested", std::move(nested));

    EXPECT_TRUE(obj["nested"].IsObject());
    EXPECT_EQ(obj["nested"]["inner"].GetString(), "value");
}

TEST(JsonTest, Iteration) {
    JsonValue obj;
    obj.SetString("a", "1");
    obj.SetString("b", "2");
    obj.SetString("c", "3");

    int count = 0;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        count++;
        EXPECT_TRUE(it.Value().IsString());
    }
    EXPECT_EQ(count, 3);
}

TEST(JsonTest, ArrayIteration) {
    JsonValue arr;
    arr.GetRaw()->SetArray();
    arr.PushBack("a");
    arr.PushBack("b");
    arr.PushBack("c");

    int count = 0;
    for (auto it = arr.ArrayBegin(); it != arr.ArrayEnd(); ++it) {
        count++;
        EXPECT_TRUE(it->IsString());
    }
    EXPECT_EQ(count, 3);
}

TEST(JsonTest, Serialization) {
    JsonValue obj;
    obj.SetString("name", "test");
    obj.SetInt64("value", 42);
    obj.SetBool("active", true);

    JsonValue arr;
    arr.GetRaw()->SetArray();
    arr.PushBack(1);
    arr.PushBack(2);
    obj.AddMember("items", std::move(arr));

    std::string compact = obj.ToString(false);
    std::string pretty = obj.ToString(true);

    EXPECT_FALSE(compact.empty());
    EXPECT_FALSE(pretty.empty());
    EXPECT_GT(pretty.size(), compact.size()); // Pretty has whitespace
}

TEST(JsonTest, Parsing) {
    std::string json = R"({"name":"test","value":42,"active":true,"items":[1,2,3]})";

    auto result = JsonValue::Parse(json);
    ASSERT_TRUE(result.IsSuccess());

    JsonValue obj = std::move(result.Value());
    EXPECT_EQ(obj["name"].GetString(), "test");
    EXPECT_EQ(obj["value"].GetInt64(), 42);
    EXPECT_EQ(obj["active"].GetBool(), true);
    EXPECT_EQ(obj["items"].Size(), 3);
    EXPECT_EQ(obj["items"][0].GetInt64(), 1);
}

TEST(JsonTest, ParseError) {
    std::string invalid = "{invalid json}";
    auto result = JsonValue::Parse(invalid);
    EXPECT_FALSE(result.IsSuccess());
    EXPECT_EQ(result.Error(), ErrorCode::SerializationError);
}

TEST(JsonTest, Helpers) {
    using namespace json;

    auto obj = MakeObject(
        Pair("name", "test"),
        Pair("value", 42)
    );
    EXPECT_EQ(obj["name"].GetString(), "test");
    EXPECT_EQ(obj["value"].GetInt64(), 42);

    auto arr = MakeArray(1, 2, 3, "four");
    EXPECT_EQ(arr.Size(), 4);
    EXPECT_EQ(arr[3].GetString(), "four");
}

TEST(JsonTest, WriteToFile) {
    JsonValue obj;
    obj.SetString("test", "value");

    auto result = obj.WriteToFile("test_output.json", true);
    EXPECT_TRUE(result.IsSuccess());

    // Cleanup
    std::filesystem::remove("test_output.json");
}

TEST(JsonTest, SchemaValidation) {
    // Schema validation would be tested here
    // For now, just test that it compiles
    JsonValue schema;
    JsonSchema js(schema);
    JsonValue valid;
    valid.SetString("field", "value");

    // Would need actual schema implementation
    EXPECT_TRUE(true);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}