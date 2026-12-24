#pragma once

#include "ErrorHandling.h"

#include <cstdint>
#include <format>
#include <string>

namespace Noble::Logger {

    enum class Level : std::uint8_t { DEBUG, VERBOSE, INFO, WARNING, ERROR, FATAL, COUNT };

    void init();
    void shutdown();

    // std::string overloads

    void log(Level level, const std::string& message);

    void debug  (const std::string& message);
    void verbose(const std::string& message);
    void info   (const std::string& message);
    void warning(const std::string& message);
    void error  (const std::string& message);
    void fatal  (const std::string& message);

    // std::format_string overloads

    template<typename... Args>
    void log(const Level level, std::format_string<Args...> fmt, Args&&... args) {
        log(level, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    void debug(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::DEBUG, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void verbose(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::VERBOSE, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void info(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::INFO, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void warning(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::WARNING, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void error(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::ERROR, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void fatal(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::FATAL, fmt, std::forward<Args>(args)...);
    }

    // Noble::Failure overloads

    void error(const Failure& failure);
    void fatal(const Failure& failure);

    class Manager {
    public:
        Manager();
        ~Manager();
    };

} // namespace Noble::Logger
