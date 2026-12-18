#pragma once

#include <format>
#include <utility>
#include <chrono>
#include <print>

/**
 * @brief Log levels.
 */
enum class LogLevel {
    DEBUG,   ///< Debug messages.
    INFO,    ///< Informational messages.
    WARNING, ///< Warnings.
    ERROR    ///< Errors.
};

/**
 * @brief Logger class.
 */
class Logger {
    public:
        /**
         * @brief Get the Logger instance.
         * @return Logger& The Logger instance.
         */
        static Logger& instance();

        /**
         * @brief Set the log level.
         * @param lvl The log level.
         */
        void setLogLevel(LogLevel lvl);

        /**
         * @brief Log a message.
         * @tparam Args The argument types.
         * @param level The log level.
         * @param fmt The format string.
         * @param args The arguments.
         */
        template <class... Args>
        void log(LogLevel level, std::format_string<Args...> fmt, Args&&... args) const;

        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

    private:
        Logger() = default;

        std::FILE* target_ = stderr;
        LogLevel lvl_ = LogLevel::INFO;
};

inline Logger& Logger::instance() {
    static Logger instance;
    return instance;
}

inline void Logger::setLogLevel(const LogLevel lvl) {
    lvl_ = lvl;
}

template <class... Args>
void Logger::log(const LogLevel level, std::format_string<Args...> fmt, Args&&... args) const {
    if (std::to_underlying(level) < std::to_underlying(lvl_)) return;

    //  I ain't going to do C++26 things here
    static constexpr std::string_view names[] = {"DEBUG", "INFO", "WARN", "ERROR"};
    std::println(target_, "{:%Y-%m-%d %H:%M:%S} [{}] {}",
        std::chrono::system_clock::now(),
        names[std::to_underlying(level)],
        std::format(fmt, std::forward<Args>(args)...)
    );
    std::fflush(target_);
}

