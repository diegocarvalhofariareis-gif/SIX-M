#include <gtest/gtest.h>
#include <sixm/string_utils.hpp>

using namespace sixm;

TEST(StringUtilsTest, CaseInsensitive) {
    EXPECT_TRUE(IEquals("Test", "test"));
    EXPECT_TRUE(IEquals("TEST", "test"));
    EXPECT_FALSE(IEquals("Test", "other"));

    EXPECT_TRUE(IStartsWith("Hello World", "hello"));
    EXPECT_TRUE(IEndsWith("Hello World", "world"));
}

TEST(StringUtilsTest, Trim) {
    EXPECT_EQ(Trim("  hello  "), "hello");
    EXPECT_EQ(TrimLeft("  hello"), "hello");
    EXPECT_EQ(TrimRight("hello  "), "hello");
    EXPECT_EQ(TrimCopy("\t\nhello\r\n"), "hello");
}

TEST(StringUtilsTest, Split) {
    auto parts = Split("a,b,c", ",");
    ASSERT_EQ(parts.size(), 3);
    EXPECT_EQ(parts[0], "a");
    EXPECT_EQ(parts[1], "b");
    EXPECT_EQ(parts[2], "c");

    // Empty parts
    parts = Split("a,,c", ",", true);
    ASSERT_EQ(parts.size(), 3);
    EXPECT_EQ(parts[1], "");
}

TEST(StringUtilsTest, SplitLines) {
    auto lines = SplitLines("line1\nline2\r\nline3");
    ASSERT_EQ(lines.size(), 3);
    EXPECT_EQ(lines[0], "line1");
    EXPECT_EQ(lines[1], "line2");
    EXPECT_EQ(lines[2], "line3");
}

TEST(StringUtilsTest, SplitFirstLast) {
    auto [first, rest] = SplitFirst("a=b=c", "=");
    EXPECT_EQ(first, "a");
    EXPECT_EQ(rest, "b=c");

    auto [head, last] = SplitLast("a=b=c", "=");
    EXPECT_EQ(head, "a=b");
    EXPECT_EQ(last, "c");
}

TEST(StringUtilsTest, Join) {
    std::vector<std::string> parts = {"a", "b", "c"};
    EXPECT_EQ(Join(parts, ","), "a,b,c");
    EXPECT_EQ(Join(parts, ""), "abc");
}

TEST(StringUtilsTest, Replace) {
    EXPECT_EQ(Replace("hello world", "world", "there"), "hello there");
    EXPECT_EQ(ReplaceAll("a a a", "a", "b"), "b b b");
}

TEST(StringUtilsTest, StartsWithEndsWith) {
    EXPECT_TRUE(StartsWith("hello world", "hello"));
    EXPECT_FALSE(StartsWith("hello", "hello world"));
    EXPECT_TRUE(EndsWith("hello world", "world"));
    EXPECT_FALSE(EndsWith("hello", "hello world"));
}

TEST(StringUtilsTest, CaseConversion) {
    EXPECT_EQ(ToLower("HELLO"), "hello");
    EXPECT_EQ(ToUpper("hello"), "HELLO");

    std::string s = "Hello";
    ToLowerInPlace(s);
    EXPECT_EQ(s, "hello");

    s = "Hello";
    ToUpperInPlace(s);
    EXPECT_EQ(s, "HELLO");
}

TEST(StringUtilsTest, ParseNumbers) {
    EXPECT_EQ(ParseInt("42"), 42);
    EXPECT_EQ(ParseInt("-10"), -10);
    EXPECT_EQ(ParseInt("0xFF", 16), 255);
    EXPECT_FALSE(ParseInt("abc").has_value());

    EXPECT_EQ(ParseUInt("42"), 42u);
    EXPECT_FALSE(ParseUInt("-10").has_value());

    EXPECT_FLOAT_EQ(ParseFloat("3.14"), 3.14);
    EXPECT_FLOAT_EQ(ParseFloat("-2.5"), -2.5);
    EXPECT_FALSE(ParseFloat("abc").has_value());
}

TEST(StringUtilsTest, FormatNumbers) {
    EXPECT_EQ(FormatInt(42), "42");
    EXPECT_EQ(FormatInt(-10), "-10");
    EXPECT_EQ(FormatInt(255, 16), "ff");

    EXPECT_EQ(FormatUInt(42u), "42");
    EXPECT_EQ(FormatUInt(255u, 16), "ff");

    EXPECT_EQ(FormatFloat(3.14159, 2), "3.14");
    EXPECT_EQ(FormatFloat(3.14159, 4), "3.1416");
}

TEST(StringUtilsTest, FormatBytes) {
    EXPECT_EQ(FormatBytes(500), "500.00 B");
    EXPECT_EQ(FormatBytes(1500), "1.46 KB");
    EXPECT_EQ(FormatBytes(1500000), "1.43 MB");
    EXPECT_EQ(FormatBytes(1500000000), "1.40 GB");
}

TEST(StringUtilsTest, StringBuilder) {
    StringBuilder sb;
    sb.Append("Hello").Append(" ").Append("World");
    EXPECT_EQ(sb.ToString(), "Hello World");

    sb.Clear();
    sb.Append(42).Append(" ").Append(3.14);
    EXPECT_EQ(sb.ToString(), "42 3.14");

    sb.Clear();
    sb.AppendFormat("Value: {}", 42);
    EXPECT_EQ(sb.ToString(), "Value: 42");
}

TEST(StringUtilsTest, Path) {
    EXPECT_EQ(path::Join("a", "b"), "a/b");
    EXPECT_EQ(path::Join({"a", "b", "c"}), "a/b/c");
    EXPECT_EQ(path::Normalize("a//b/../c"), "a/c");
    EXPECT_EQ(path::GetDirectory("/a/b/c.txt"), "/a/b");
    EXPECT_EQ(path::GetFilename("/a/b/c.txt"), "c.txt");
    EXPECT_EQ(path::GetStem("/a/b/c.txt"), "c");
    EXPECT_EQ(path::GetExtension("/a/b/c.txt"), "txt");
    EXPECT_TRUE(path::IsAbsolute("/a/b"));
    EXPECT_TRUE(path::IsAbsolute("C:/a/b"));
    EXPECT_FALSE(path::IsAbsolute("a/b"));
}

TEST(StringUtilsTest, Glob) {
    EXPECT_TRUE(MatchGlob("test.txt", "*.txt"));
    EXPECT_TRUE(MatchGlob("test.txt", "test.*"));
    EXPECT_TRUE(MatchGlob("test.txt", "test.tx?"));
    EXPECT_FALSE(MatchGlob("test.txt", "*.log"));
    EXPECT_TRUE(MatchGlob("abc", "a?c"));
    EXPECT_FALSE(MatchGlob("abcd", "a?c"));
}

TEST(StringUtilsTest, Regex) {
    EXPECT_TRUE(MatchRegex("test123", "test\\d+"));
    EXPECT_FALSE(MatchRegex("test", "test\\d+"));
    EXPECT_TRUE(MatchRegex("TEST", "test", true)); // case insensitive not directly supported
}

TEST(StringUtilsTest, Interner) {
    StringInterner interner;
    auto s1 = interner.Intern("hello");
    auto s2 = interner.Intern("hello");
    auto s3 = interner.Intern("world");

    EXPECT_EQ(s1, s2);
    EXPECT_NE(s1, s3);
    EXPECT_EQ(s1.data(), s2.data()); // Same pointer
    EXPECT_EQ(interner.Size(), 2);

    interner.Clear();
    EXPECT_EQ(interner.Size(), 0);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}