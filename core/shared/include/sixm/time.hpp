#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <chrono>
#include <string>
#include <string_view>

namespace sixm {

// -----------------------------------------------------------------------------
// Time Types (High-Resolution, Cross-Platform)
// -----------------------------------------------------------------------------
using Timestamp   = int64;   // Microseconds since epoch
using Duration    = int64;   // Microseconds
using TickCount   = uint64;  // Raw platform ticks

// -----------------------------------------------------------------------------
// Clock Abstractions
// -----------------------------------------------------------------------------
class SIXM_SHARED_API RealTimeClock {
public:
    [[nodiscard]] static Timestamp Now() noexcept;
    [[nodiscard]] static Timestamp NowUtc() noexcept;
    [[nodiscard]] static std::string ToString(Timestamp ts, std::string_view format = "%Y-%m-%d %H:%M:%S") noexcept;
    [[nodiscard]] static Result<Timestamp> FromString(std::string_view str, std::string_view format = "%Y-%m-%d %H:%M:%S") noexcept;
};

class SIXM_SHARED_API SteadyClock {
public:
    [[nodiscard]] static TickCount Now() noexcept;
    [[nodiscard]] static Duration ToMicroseconds(TickCount ticks) noexcept;
    [[nodiscard]] static TickCount FromMicroseconds(Duration us) noexcept;
};

class SIXM_SHARED_API GameClock {
    // Synchronized with game engine time
public:
    [[nodiscard]] static Timestamp Now() noexcept;
    [[nodiscard]] static float TimeScale() noexcept;
    static void SetTimeScale(float scale) noexcept;
};

// -----------------------------------------------------------------------------
// Timer / Stopwatch
// -----------------------------------------------------------------------------
class SIXM_SHARED_API Timer {
    TickCount start_;
    bool running_;

public:
    Timer() noexcept : start_(0), running_(false) {}

    void Start() noexcept { start_ = SteadyClock::Now(); running_ = true; }
    void Stop() noexcept { running_ = false; }
    void Reset() noexcept { start_ = 0; running_ = false; }

    [[nodiscard]] Duration Elapsed() const noexcept {
        if (!running_) return 0;
        return SteadyClock::ToMicroseconds(SteadyClock::Now() - start_);
    }

    [[nodiscard]] float ElapsedSeconds() const noexcept { return Elapsed() / 1'000'000.0f; }
    [[nodiscard]] float ElapsedMilliseconds() const noexcept { return Elapsed() / 1'000.0f; }
    [[nodiscard]] bool IsRunning() const noexcept { return running_; }
};

class SIXM_SHARED_API FrameTimer {
    TickCount lastFrame_;
    float deltaTime_;
    float timeScale_;

public:
    FrameTimer() noexcept : lastFrame_(SteadyClock::Now()), deltaTime_(0), timeScale_(1.0f) {}

    void Tick() noexcept {
        TickCount now = SteadyClock::Now();
        deltaTime_ = SteadyClock::ToMicroseconds(now - lastFrame_) / 1'000'000.0f * timeScale_;
        lastFrame_ = now;
    }

    [[nodiscard]] float DeltaTime() const noexcept { return deltaTime_; }
    [[nodiscard]] float DeltaTimeMs() const noexcept { return deltaTime_ * 1000.0f; }
    [[nodiscard]] float TimeScale() const noexcept { return timeScale_; }
    void SetTimeScale(float scale) noexcept { timeScale_ = scale; }
};

// -----------------------------------------------------------------------------
// Rate Limiter / Throttle
// -----------------------------------------------------------------------------
class SIXM_SHARED_API RateLimiter {
    Duration interval_;
    Timestamp nextAllowed_;

public:
    explicit RateLimiter(Duration interval_us) noexcept : interval_(interval_us), nextAllowed_(0) {}

    [[nodiscard]] bool TryAcquire() noexcept {
        Timestamp now = RealTimeClock::Now();
        if (now >= nextAllowed_) {
            nextAllowed_ = now + interval_;
            return true;
        }
        return false;
    }

    [[nodiscard]] Duration TimeUntilReady() const noexcept {
        Timestamp now = RealTimeClock::Now();
        return now < nextAllowed_ ? nextAllowed_ - now : 0;
    }

    void Reset() noexcept { nextAllowed_ = 0; }
};

// -----------------------------------------------------------------------------
// Time Utilities
// -----------------------------------------------------------------------------
namespace time_util {
    [[nodiscard]] SIXM_FORCE_INLINE Duration Seconds(float s) noexcept { return static_cast<Duration>(s * 1'000'000); }
    [[nodiscard]] SIXM_FORCE_INLINE Duration Milliseconds(int64 ms) noexcept { return ms * 1'000; }
    [[nodiscard]] SIXM_FORCE_INLINE Duration Microseconds(int64 us) noexcept { return us; }
    [[nodiscard]] SIXM_FORCE_INLINE Duration Minutes(float m) noexcept { return static_cast<Duration>(m * 60'000'000); }
    [[nodiscard]] SIXM_FORCE_INLINE Duration Hours(float h) noexcept { return static_cast<Duration>(h * 3'600'000'000); }

    [[nodiscard]] SIXM_FORCE_INLINE float ToSeconds(Duration d) noexcept { return d / 1'000'000.0f; }
    [[nodiscard]] SIXM_FORCE_INLINE int64 ToMilliseconds(Duration d) noexcept { return d / 1'000; }
    [[nodiscard]] SIXM_FORCE_INLINE int64 ToMicroseconds(Duration d) noexcept { return d; }
}

} // namespace sixm

// -----------------------------------------------------------------------------
// std::chrono Integration
// -----------------------------------------------------------------------------
namespace std::chrono {
    template<> struct duration_values<sixm::Duration> {
        static constexpr sixm::Duration zero() noexcept { return 0; }
        static constexpr sixm::Duration min() noexcept { return std::numeric_limits<sixm::Duration>::min(); }
        static constexpr sixm::Duration max() noexcept { return std::numeric_limits<sixm::Duration>::max(); }
    };
}