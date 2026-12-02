#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/daily_file_sink.h>
#include <spdlog/fmt/ostr.h>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <mutex>

namespace sixm {

// -----------------------------------------------------------------------------
// Log Levels (Extended from spdlog)
// -----------------------------------------------------------------------------
enum class LogLevel : int {
    Trace    = 0,  // Spammy debug
    Debug    = 1,  // Debug info
    Info     = 2,  // General info
    Warning  = 3,  // Warning
    Error    = 4,  // Error
    Critical = 5,  // Fatal/Crash
    Off      = 6,  // Disable
};

// -----------------------------------------------------------------------------
// Log Categories (Subsystems)
// -----------------------------------------------------------------------------
enum class LogCategory : uint32 {
    General     = 0,
    Core        = 1,
    Client      = 2,
    Server      = 3,
    Scripting   = 4,
    Networking  = 5,
    Streaming   = 6,
    Security    = 7,
    Assets      = 8,
    Audio       = 9,
    Render      = 10,
    Physics     = 11,
    AI          = 12,
    UI          = 13,
    Input       = 14,
    Resources   = 15,
    Max         = 16,
};

// -----------------------------------------------------------------------------
// Logger Interface
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ILogger {
public:
    virtual ~ILogger() = default;
    virtual void Log(LogLevel level, LogCategory category, std::string_view message) = 0;
    virtual void Log(LogLevel level, LogCategory category, std::string_view fmt, fmt::format_args args) = 0;
    virtual bool ShouldLog(LogLevel level, LogCategory category) const = 0;
    virtual void SetLevel(LogLevel level, LogCategory category = LogCategory::General) = 0;
    virtual void Flush() = 0;
};

// -----------------------------------------------------------------------------
// Log Manager (Singleton)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API LogManager {
    struct CategoryConfig {
        LogLevel level = LogLevel::Info;
        std::shared_ptr<spdlog::logger> logger;
    };

    std::array<CategoryConfig, static_cast<size_t>(LogCategory::Max)> categories_;
    std::shared_ptr<spdlog::logger> root_logger_;
    LogLevel global_level_ = LogLevel::Info;
    std::mutex mutex_;

    LogManager() = default;

public:
    SIXM_NODISCARD static LogManager& Instance() noexcept {
        static LogManager instance;
        return instance;
    }

    // Initialize with default sinks
    void Initialize(std::string_view log_dir = "", bool console = true);

    // Category control
    void SetLevel(LogCategory category, LogLevel level) noexcept;
    void SetGlobalLevel(LogLevel level) noexcept;
    [[nodiscard]] LogLevel GetLevel(LogCategory category) const noexcept;
    [[nodiscard]] bool ShouldLog(LogCategory category, LogLevel level) const noexcept;

    // Logging
    void Log(LogCategory category, LogLevel level, std::string_view message);
    template<typename... Args>
    void LogFmt(LogCategory category, LogLevel level, std::string_view fmt, Args&&... args) {
        if (!ShouldLog(category, level)) return;
        auto& cat = categories_[static_cast<size_t>(category)];
        if (cat.logger) {
            cat.logger->log(static_cast<spdlog::level::level_enum>(level), fmt, std::forward<Args>(args)...);
        }
    }

    // Flush all
    void Flush() noexcept;

    // Get spdlog logger for advanced use
    [[nodiscard]] std::shared_ptr<spdlog::logger> GetLogger(LogCategory category) noexcept;
};

// -----------------------------------------------------------------------------
// Convenience Macros
// -----------------------------------------------------------------------------
#define SIXM_LOG(cat, level, ...) \
    sixm::LogManager::Instance().LogFmt(sixm::LogCategory::cat, sixm::LogLevel::level, __VA_ARGS__)

#define SIXM_TRACE(cat, ...)    SIXM_LOG(cat, Trace,    __VA_ARGS__)
#define SIXM_DEBUG(cat, ...)    SIXM_LOG(cat, Debug,    __VA_ARGS__)
#define SIXM_INFO(cat, ...)     SIXM_LOG(cat, Info,     __VA_ARGS__)
#define SIXM_WARN(cat, ...)     SIXM_LOG(cat, Warning,  __VA_ARGS__)
#define SIXM_ERROR(cat, ...)    SIXM_LOG(cat, Error,    __VA_ARGS__)
#define SIXM_CRITICAL(cat, ...) SIXM_LOG(cat, Critical, __VA_ARGS__)

// Conditional logging (only evaluates args if enabled)
#define SIXM_LOG_IF(cat, level, condition, ...) \
    do { if (condition) SIXM_LOG(cat, level, __VA_ARGS__); } while(0)

// -----------------------------------------------------------------------------
// Scoped Logger (for RAII timing, context)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ScopedLog {
    LogCategory category_;
    LogLevel level_;
    std::string message_;
    Timer timer_;

public:
    ScopedLog(LogCategory cat, LogLevel lvl, std::string_view msg) noexcept
        : category_(cat), level_(lvl), message_(msg) {
        timer_.Start();
        LogManager::Instance().LogFmt(category_, level_, "[BEGIN] {}", message_);
    }

    ~ScopedLog() noexcept {
        timer_.Stop();
        LogManager::Instance().LogFmt(category_, level_, "[END] {} ({:.2f}ms)", message_, timer_.ElapsedMilliseconds());
    }
};

#define SIXM_SCOPED_LOG(cat, level, msg) sixm::ScopedLog SIXM_CONCAT(_scoped_log_, __LINE__)(sixm::LogCategory::cat, sixm::LogLevel::level, msg)

} // namespace sixm