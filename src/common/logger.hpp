#pragma once

#include <format>
#include <utility>
#include <chrono>
#include <print>

/**
 * @brief Log levels.
 */
enum class LogLevel {
    Debug,   ///< Debug messages.
    Info,    ///< Informational messages.
    Warn,    ///< Warnings.
    Error    ///< Errors.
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

        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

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

    private:
        Logger() = default;

        std::FILE* target_ = stderr;
        LogLevel lvl_ = LogLevel::Info;

        static constexpr std::string_view LogLevelNames[] = {"DEBUG", "INFO", "WARN", "ERROR"};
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

    using namespace std::chrono;

    constexpr auto getTime = [] -> time_point<system_clock, milliseconds> {
        using namespace std::chrono_literals;
        const auto time = system_clock::now() + 8h;
        return floor<milliseconds>(time);
    };

    std::println(target_, "{:%Y-%m-%d %H:%M:%S} [{}] {}",
        getTime(),
        LogLevelNames[std::to_underlying(level)],
        std::format(fmt, std::forward<Args>(args)...)
    );
    std::fflush(target_);
}

