#pragma once

#include "ErrorHandling.h"

#include <cstdint>
#include <format>
#include <string_view>

namespace Noble::Logger {

    enum class Level : std::uint8_t { DEBUG, VERBOSE, INFO, WARNING, ERROR, FATAL, COUNT };

    class Manager {
    public:
        Manager();
        ~Manager();
    };

    void init();
    void shutdown();

    // ------ std::string overloads ------

    // Message overloads

    void log(Level level, std::string_view message);
    void logDomain(Level level, std::string_view domain, std::string_view message);

    void debug  (std::string_view message);
    void verbose(std::string_view message);
    void info   (std::string_view message);
    void warning(std::string_view message);
    void error  (std::string_view message);
    void fatal  (std::string_view message);

    // ------ std::format_string overloads ------

    // Message overloads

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

    class Channel {
    public:
        explicit constexpr Channel(const std::string_view domain) : _domain(domain) {}

        // ------ std::string overloads ------

        void log(const Level level, const std::string_view message) const {
            logDomain(level, _domain, message);
        }

        void debug  (const std::string_view message) const { log(Level::DEBUG  , message); }
        void verbose(const std::string_view message) const { log(Level::VERBOSE, message); }
        void info   (const std::string_view message) const { log(Level::INFO   , message); }
        void warning(const std::string_view message) const { log(Level::WARNING, message); }
        void error  (const std::string_view message) const { log(Level::ERROR  , message); }
        void fatal  (const std::string_view message) const { log(Level::FATAL  , message); }

        // ------ std::format_string overloads ------

        template<typename... Args>
        void log(const Level level, std::format_string<Args...> fmt, Args&&... args) const {
            logDomain(level, _domain, std::format(fmt, std::forward<Args>(args)...));
        }

        template<typename... Args>
        void debug(std::format_string<Args...> fmt, Args&&... args) const {
            log(Level::DEBUG, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        void verbose(std::format_string<Args...> fmt, Args&&... args) const {
            log(Level::VERBOSE, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        void info(std::format_string<Args...> fmt, Args&&... args) const {
            log(Level::INFO, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        void warning(std::format_string<Args...> fmt, Args&&... args) const {
            log(Level::WARNING, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        void error(std::format_string<Args...> fmt, Args&&... args) const {
            log(Level::ERROR, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        void fatal(std::format_string<Args...> fmt, Args&&... args) const {
            log(Level::FATAL, fmt, std::forward<Args>(args)...);
        }

    private:
        std::string_view _domain;
    };

} // namespace Noble::Logger
