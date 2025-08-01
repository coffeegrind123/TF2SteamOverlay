/**
 * @file Logger.h
 * @brief Logging system for TF2 Steam Overlay
 * @author TF2 Steam Overlay Team
 * @version 2.0.0
 * @date 2025-01-08
 */

#pragma once

#include <cstdarg>

// Prevent Windows.h macros from conflicting with our enum
#ifdef ERROR
#undef ERROR
#endif

namespace TF2Overlay {
    namespace Logging {
        /**
         * @brief Log levels for different types of messages
         */
        enum class LogLevel {
            DEBUG,      ///< Debug information
            INFO,       ///< General information
            WARNING,    ///< Warning messages
            ERROR,      ///< Error messages
            CRITICAL    ///< Critical errors
        };

        /**
         * @brief Initialize the logging system
         * @return true if initialization was successful
         */
        bool Initialize();

        /**
         * @brief Shutdown the logging system
         */
        void Shutdown();

        /**
         * @brief Log a message with specified level
         * @param level Log level
         * @param format Printf-style format string
         * @param ... Variable arguments
         */
        void Log(LogLevel level, const char* format, ...);

        /**
         * @brief Log a debug message
         * @param format Printf-style format string
         * @param ... Variable arguments
         */
        void Debug(const char* format, ...);

        /**
         * @brief Log an info message
         * @param format Printf-style format string
         * @param ... Variable arguments
         */
        void Info(const char* format, ...);

        /**
         * @brief Log a warning message
         * @param format Printf-style format string
         * @param ... Variable arguments
         */
        void Warning(const char* format, ...);

        /**
         * @brief Log an error message
         * @param format Printf-style format string
         * @param ... Variable arguments
         */
        void Error(const char* format, ...);

        /**
         * @brief Log a critical error message
         * @param format Printf-style format string
         * @param ... Variable arguments
         */
        void Critical(const char* format, ...);

        /**
         * @brief Flush all log outputs
         */
        void Flush();
    }
}

// Convenience macros for logging
#define LOG_DEBUG(fmt, ...) TF2Overlay::Logging::Debug(fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...) TF2Overlay::Logging::Info(fmt, ##__VA_ARGS__)
#define LOG_WARNING(fmt, ...) TF2Overlay::Logging::Warning(fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) TF2Overlay::Logging::Error(fmt, ##__VA_ARGS__)
#define LOG_CRITICAL(fmt, ...) TF2Overlay::Logging::Critical(fmt, ##__VA_ARGS__)