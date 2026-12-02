#include <gtest/gtest.h>
#include <sixm/types.hpp>
#include <sixm/guid.hpp>
#include <sixm/hash.hpp>
#include <sixm/time.hpp>
#include <sixm/result.hpp>

using namespace sixm;

// -----------------------------------------------------------------------------
// Types Tests
// -----------------------------------------------------------------------------
TEST(TypesTest, BasicTypes) {
    EXPECT_EQ(sizeof(int8), 1);
    EXPECT_EQ(sizeof(int16), 2);
    EXPECT_EQ(sizeof(int32), 4);
    EXPECT_EQ(sizeof(int64), 8);
    EXPECT_EQ(sizeof(uint8), 1);
    EXPECT_EQ(sizeof(uint16), 2);
    EXPECT_EQ(sizeof(uint32), 4);
    EXPECT_EQ(sizeof(uint64), 8);
    EXPECT_EQ(sizeof(float32), 4);
    EXPECT_EQ(sizeof(float64), 8);
}

TEST(TypesTest, Vector3Operations) {
    Vector3 a(1.0f, 2.0f, 3.0f);
    Vector3 b(4.0f, 5.0f, 6.0f);

    EXPECT_FLOAT_EQ((a + b).x, 5.0f);
    EXPECT_FLOAT_EQ((a - b).x, -3.0f);
    EXPECT_FLOAT_EQ((a * 2.0f).x, 2.0f);
    EXPECT_FLOAT_EQ((a / 2.0f).x, 0.5f);

    EXPECT_FLOAT_EQ(a.Length(), std::sqrt(14.0f));
    EXPECT_FLOAT_EQ(a.LengthSquared(), 14.0f);

    Vector3 normalized = a.Normalized();
    EXPECT_NEAR(normalized.Length(), 1.0f, 0.0001f);
}

TEST(TypesTest, Vector4Operations) {
    Vector4 a(1.0f, 2.0f, 3.0f, 4.0f);
    Vector4 b(4.0f, 3.0f, 2.0f, 1.0f);

    EXPECT_FLOAT_EQ((a + b).x, 5.0f);
    EXPECT_FLOAT_EQ((a - b).x, -3.0f);
}

TEST(TypesTest, ColorConstruction) {
    Color c1(255, 128, 64, 255);
    EXPECT_EQ(c1.r, 255);
    EXPECT_EQ(c1.g, 128);
    EXPECT_EQ(c1.b, 64);
    EXPECT_EQ(c1.a, 255);

    Color c2(1.0f, 0.5f, 0.25f, 1.0f);
    EXPECT_EQ(c2.r, 255);
    EXPECT_EQ(c2.g, 127);
    EXPECT_EQ(c2.b, 63);
    EXPECT_EQ(c2.a, 255);
}

TEST(TypesTest, Matrix4x4) {
    Matrix4x4 m;
    // Should be identity
    for (int i = 0; i < 16; ++i) {
        if (i % 5 == 0) EXPECT_FLOAT_EQ(m.m[i], 1.0f);
        else EXPECT_FLOAT_EQ(m.m[i], 0.0f);
    }

    m.SetPosition(Vector3(10, 20, 30));
    Vector3 pos = m.GetPosition();
    EXPECT_FLOAT_EQ(pos.x, 10.0f);
    EXPECT_FLOAT_EQ(pos.y, 20.0f);
    EXPECT_FLOAT_EQ(pos.z, 30.0f);
}

TEST(TypesTest, Constants) {
    EXPECT_EQ(INVALID_ENTITY_HANDLE, std::numeric_limits<EntityHandle>::max());
    EXPECT_EQ(INVALID_PLAYER_HANDLE, std::numeric_limits<PlayerHandle>::max());
    EXPECT_EQ(INVALID_NET_ID, 0);
    EXPECT_EQ(INVALID_ASSET_HASH, 0);
}

// -----------------------------------------------------------------------------
// GUID Tests
// -----------------------------------------------------------------------------
TEST(GuidTest, NewGuid) {
    Guid g1 = Guid::NewGuid();
    Guid g2 = Guid::NewGuid();

    EXPECT_NE(g1, g2);
    EXPECT_NE(g1.ToString(), g2.ToString());
}

TEST(GuidTest, Parse) {
    std::string str = "12345678-1234-5678-1234-567812345678";
    auto result = Guid::Parse(str);
    ASSERT_TRUE(result.IsSuccess());

    Guid g = result.Value();
    EXPECT_EQ(g.ToString(), str);
}

TEST(GuidTest, ParseHex) {
    std::string hex = "12345678123456781234567812345678";
    auto result = Guid::ParseHex(hex);
    ASSERT_TRUE(result.IsSuccess());

    Guid g = result.Value();
    EXPECT_EQ(g.ToHexString(), hex);
}

TEST(GuidTest, NameBased) {
    Guid ns = Guid::NewGuid();
    Guid g1 = Guid::NewGuid(ns, "test");
    Guid g2 = Guid::NewGuid(ns, "test");

    EXPECT_EQ(g1, g2); // Same namespace + name = same GUID

    Guid g3 = Guid::NewGuid(ns, "other");
    EXPECT_NE(g1, g3);
}

TEST(GuidTest, Hash) {
    Guid g = Guid::NewGuid();
    size_t h1 = g.Hash();
    size_t h2 = std::hash<Guid>{}(g);
    EXPECT_EQ(h1, h2);
}

// -----------------------------------------------------------------------------
// Hash Tests
// -----------------------------------------------------------------------------
TEST(HashTest, JenkinsHash) {
    uint32 h1 = JenkinsHash("test");
    uint32 h2 = JenkinsHash("test");
    EXPECT_EQ(h1, h2);

    uint32 h3 = JenkinsHash("different");
    EXPECT_NE(h1, h3);
}

TEST(HashTest, RageHash) {
    uint32 h32 = RageHash32("test");
    uint64 h64 = RageHash64("test");

    EXPECT_EQ(h32, static_cast<uint32>(h64));

    // Case insensitive
    EXPECT_EQ(RageHash32("TEST"), RageHash32("test"));
    EXPECT_EQ(RageHash32("Test"), RageHash32("test"));
}

TEST(HashTest, Fnv1a) {
    uint32 h32 = Fnv1a32("test");
    uint64 h64 = Fnv1a64("test");

    // Known test vectors
    EXPECT_EQ(Fnv1a32(""), 2166136261u);
    EXPECT_EQ(Fnv1a64(""), 14695981039346656037ull);
}

TEST(HashTest, XxHash64) {
    uint64 h1 = XxHash64("test");
    uint64 h2 = XxHash64("test");
    EXPECT_EQ(h1, h2);

    uint64 h3 = XxHash64("different");
    EXPECT_NE(h1, h3);
}

TEST(HashTest, CompileTimeHash) {
    constexpr uint32 h32 = ConstFnv1a32("test");
    constexpr uint64 h64 = ConstFnv1a64("test");

    EXPECT_EQ(h32, Fnv1a32("test"));
    EXPECT_EQ(h64, Fnv1a64("test"));
}

TEST(HashTest, Literals) {
    constexpr uint32 h32 = "test"_h32;
    constexpr uint64 h64 = "test"_h64;

    EXPECT_EQ(h32, Fnv1a32("test"));
    EXPECT_EQ(h64, Fnv1a64("test"));
}

TEST(HashTest, HashCombine) {
    uint64 h1 = 12345;
    uint64 h2 = 67890;
    uint64 combined = HashCombine(h1, h2);

    EXPECT_NE(combined, h1);
    EXPECT_NE(combined, h2);
}

// -----------------------------------------------------------------------------
// Time Tests
// -----------------------------------------------------------------------------
TEST(TimeTest, RealTimeClock) {
    Timestamp t1 = RealTimeClock::Now();
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    Timestamp t2 = RealTimeClock::Now();

    EXPECT_GT(t2, t1);
    EXPECT_GT(t2 - t1, 5000); // At least 5ms in microseconds
}

TEST(TimeTest, SteadyClock) {
    TickCount t1 = SteadyClock::Now();
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    TickCount t2 = SteadyClock::Now();

    EXPECT_GT(t2, t1);

    Duration us = SteadyClock::ToMicroseconds(t2 - t1);
    EXPECT_GT(us, 5000);
}

TEST(TimeTest, Timer) {
    Timer timer;
    timer.Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    timer.Stop();

    EXPECT_GT(timer.ElapsedMilliseconds(), 40);
    EXPECT_LT(timer.ElapsedMilliseconds(), 200);
}

TEST(TimeTest, FrameTimer) {
    FrameTimer ft;
    ft.Tick();
    float dt1 = ft.DeltaTime();

    std::this_thread::sleep_for(std::chrono::milliseconds(16));
    ft.Tick();
    float dt2 = ft.DeltaTime();

    EXPECT_GT(dt2, 0.015f);
    EXPECT_LT(dt2, 0.03f);
}

TEST(TimeTest, RateLimiter) {
    RateLimiter rl(time::Milliseconds(100));

    EXPECT_TRUE(rl.TryAcquire());
    EXPECT_FALSE(rl.TryAcquire());

    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    EXPECT_TRUE(rl.TryAcquire());
}

TEST(TimeTest, TimeUtilities) {
    EXPECT_EQ(time::Seconds(1.0), 1000000);
    EXPECT_EQ(time::Milliseconds(1000), 1000000);
    EXPECT_EQ(time::Microseconds(1000000), 1000000);

    EXPECT_FLOAT_EQ(time::ToSeconds(1000000), 1.0f);
    EXPECT_EQ(time::ToMilliseconds(1000000), 1000);
}

// -----------------------------------------------------------------------------
// Result Tests
// -----------------------------------------------------------------------------
TEST(ResultTest, Success) {
    Result<int> r = 42;
    EXPECT_TRUE(r.IsSuccess());
    EXPECT_FALSE(r.IsError());
    EXPECT_EQ(r.Value(), 42);
    EXPECT_EQ(r.ValueOr(0), 42);
}

TEST(ResultTest, Error) {
    Result<int> r = ErrorCode::NotFound;
    EXPECT_FALSE(r.IsSuccess());
    EXPECT_TRUE(r.IsError());
    EXPECT_EQ(r.Error(), ErrorCode::NotFound);
    EXPECT_EQ(r.ValueOr(0), 0);
}

TEST(ResultTest, VoidSuccess) {
    Result<void> r = Success();
    EXPECT_TRUE(r.IsSuccess());
}

TEST(ResultTest, VoidError) {
    Result<void> r = Failure(ErrorCode::PermissionDenied);
    EXPECT_FALSE(r.IsSuccess());
    EXPECT_EQ(r.Error(), ErrorCode::PermissionDenied);
}

TEST(ResultTest, AndThen) {
    Result<int> r = 10;
    auto r2 = r.AndThen([](int v) { return Result<int>(v * 2); });
    EXPECT_TRUE(r2.IsSuccess());
    EXPECT_EQ(r2.Value(), 20);

    Result<int> e = ErrorCode::NotFound;
    auto e2 = e.AndThen([](int v) { return Result<int>(v * 2); });
    EXPECT_FALSE(e2.IsSuccess());
    EXPECT_EQ(e2.Error(), ErrorCode::NotFound);
}

TEST(ResultTest, Map) {
    Result<int> r = 5;
    auto r2 = r.Map([](int v) { return v * 3; });
    EXPECT_TRUE(r2.IsSuccess());
    EXPECT_EQ(r2.Value(), 15);

    Result<int> e = ErrorCode::NotFound;
    auto e2 = e.Map([](int v) { return v * 3; });
    EXPECT_FALSE(e2.IsSuccess());
}

TEST(ResultTest, TryMacro) {
    auto func = []() -> Result<int> {
        SIXM_TRY(Result<int>(42));
        return 100;
    };

    auto result = func();
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 100);

    auto func2 = []() -> Result<int> {
        SIXM_TRY(Result<int>(ErrorCode::NotFound));
        return 100;
    };

    auto result2 = func2();
    EXPECT_FALSE(result2.IsSuccess());
    EXPECT_EQ(result2.Error(), ErrorCode::NotFound);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}