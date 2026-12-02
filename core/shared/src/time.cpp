#include <sixm/time.hpp>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace sixm {

// -----------------------------------------------------------------------------
// RealTimeClock
// -----------------------------------------------------------------------------
Timestamp RealTimeClock::Now() noexcept {
    using namespace std::chrono;
    return duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
}

Timestamp RealTimeClock::NowUtc() noexcept {
    return Now(); // system_clock is UTC
}

std::string RealTimeClock::ToString(Timestamp ts, std::string_view format) noexcept {
    std::time_t t = ts / 1'000'000;
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif

    char buf[128];
    std::strftime(buf, sizeof(buf), format.data(), &tm);
    return std::string(buf);
}

Result<Timestamp> RealTimeClock::FromString(std::string_view str, std::string_view format) noexcept {
    std::tm tm = {};
    std::istringstream ss(std::string(str));
    ss >> std::get_time(&tm, format.data());
    if (ss.fail()) return ErrorCode::InvalidArgument;

    std::time_t t = std::mktime(&tm);
    if (t == -1) return ErrorCode::InvalidArgument;

    return static_cast<Timestamp>(t) * 1'000'000;
}

// -----------------------------------------------------------------------------
// SteadyClock
// -----------------------------------------------------------------------------
TickCount SteadyClock::Now() noexcept {
    using namespace std::chrono;
    return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}

Duration SteadyClock::ToMicroseconds(TickCount ticks) noexcept {
    return ticks / 1000;
}

TickCount SteadyClock::FromMicroseconds(Duration us) noexcept {
    return us * 1000;
}

// -----------------------------------------------------------------------------
// GameClock (stub - integrates with game engine)
// -----------------------------------------------------------------------------
Timestamp GameClock::Now() noexcept {
    // TODO: Hook into game engine time
    return RealTimeClock::Now();
}

float GameClock::TimeScale() noexcept {
    return 1.0f;
}

void GameClock::SetTimeScale(float scale) noexcept {
    // TODO: Set game engine time scale
}

} // namespace sixm