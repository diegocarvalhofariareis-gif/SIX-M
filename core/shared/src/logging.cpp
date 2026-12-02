#include <sixm/logging.hpp>
#include <sixm/fs.hpp>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/daily_file_sink.h>
#include <mutex>

namespace sixm {

void LogManager::Initialize(std::string_view log_dir, bool console) {
    std::lock_guard lock(mutex_);

    std::vector<spdlog::sink_ptr> sinks;

    if (console) {
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_pattern("[%H:%M:%S.%e] [%^%l%$] [%n] %v");
        sinks.push_back(console_sink);
    }

    if (!log_dir.empty()) {
        fs::CreateDirectories(log_dir);

        auto file_sink = std::make_shared<spdlog::sinks::daily_file_sink_mt>(
            fs::Join(log_dir, "sixm.log"), 0, 0);
        file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%n] %v");
        sinks.push_back(file_sink);

        auto error_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            fs::Join(log_dir, "sixm_errors.log"), 10 * 1024 * 1024, 5);
        error_sink->set_level(spdlog::level::err);
        error_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%n] %v");
        sinks.push_back(error_sink);
    }

    root_logger_ = std::make_shared<spdlog::logger>("sixm", sinks.begin(), sinks.end());
    root_logger_->set_level(static_cast<spdlog::level::level_enum>(global_level_));
    spdlog::register_logger(root_logger_);

    // Create category loggers
    const char* category_names[] = {
        "general", "core", "client", "server", "scripting",
        "networking", "streaming", "security", "assets", "audio",
        "render", "physics", "ai", "ui", "input", "resources"
    };

    for (size_t i = 0; i < categories_.size(); ++i) {
        auto logger = std::make_shared<spdlog::logger>(category_names[i], sinks.begin(), sinks.end());
        logger->set_level(static_cast<spdlog::level::level_enum>(categories_[i].level));
        spdlog::register_logger(logger);
        categories_[i].logger = logger;
    }
}

void LogManager::SetLevel(LogCategory category, LogLevel level) noexcept {
    std::lock_guard lock(mutex_);
    if (static_cast<size_t>(category) < categories_.size()) {
        categories_[static_cast<size_t>(category)].level = level;
        if (categories_[static_cast<size_t>(category)].logger) {
            categories_[static_cast<size_t>(category)].logger->set_level(
                static_cast<spdlog::level::level_enum>(level));
        }
    }
}

void LogManager::SetGlobalLevel(LogLevel level) noexcept {
    std::lock_guard lock(mutex_);
    global_level_ = level;
    if (root_logger_) {
        root_logger_->set_level(static_cast<spdlog::level::level_enum>(level));
    }
    for (auto& cat : categories_) {
        if (cat.logger) {
            cat.logger->set_level(static_cast<spdlog::level::level_enum>(level));
        }
    }
}

LogLevel LogManager::GetLevel(LogCategory category) const noexcept {
    if (static_cast<size_t>(category) < categories_.size()) {
        return categories_[static_cast<size_t>(category)].level;
    }
    return global_level_;
}

bool LogManager::ShouldLog(LogCategory category, LogLevel level) const noexcept {
    return static_cast<int>(level) >= static_cast<int>(GetLevel(category));
}

void LogManager::Log(LogCategory category, LogLevel level, std::string_view message) {
    if (!ShouldLog(category, level)) return;

    std::lock_guard lock(mutex_);
    auto& cat = categories_[static_cast<size_t>(category)];
    if (cat.logger) {
        cat.logger->log(static_cast<spdlog::level::level_enum>(level), "{}", message);
    }
}

void LogManager::Flush() noexcept {
    std::lock_guard lock(mutex_);
    if (root_logger_) root_logger_->flush();
    for (auto& cat : categories_) {
        if (cat.logger) cat.logger->flush();
    }
}

std::shared_ptr<spdlog::logger> LogManager::GetLogger(LogCategory category) noexcept {
    std::lock_guard lock(mutex_);
    if (static_cast<size_t>(category) < categories_.size()) {
        return categories_[static_cast<size_t>(category)].logger;
    }
    return root_logger_;
}

} // namespace sixm