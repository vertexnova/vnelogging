#pragma once
/* ---------------------------------------------------------------------
 * Copyright (c) 2024 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   JULY-2024
 *
 * Autodoc:   yes
 * ----------------------------------------------------------------------
 */

#include "vertexnova/logging/export.h"
#include "vertexnova/logging/log_manager.h"
#include "vertexnova/logging/core/logger.h"
#include "vertexnova/logging/core/logger_controller.h"
#include "vertexnova/logging/core/log_stream.h"
#include "vertexnova/logging/core/log_level.h"
#include "vertexnova/logging/core/text_color.h"
#include "vertexnova/logging/core/time_stamp.h"

#include <string>
#include <memory>

namespace vne::log {

/**
 * @enum LogSinkType
 * @brief Specifies the type of log sinks available.
 *
 * This enum class defines the different types of log sinks that can be used
 * in the logging system. A log sink determines where the log messages will be
 * output.
 */
enum class LogSinkType {
    eNone = 0,                //!< No logs will be output.
    eConsole = 1 << 0,        //!< Logs will be output to the console.
    eFile = 1 << 1,           //!< Logs will be written to a file.
    eBoth = eConsole | eFile  //!< Logs will be output to both console and file.
};

/**
 * @struct LoggerConfig
 * @brief Configuration structure for setting up a logger.
 *
 * This structure holds the configuration parameters for a logger,
 * including its name, sink type, patterns for console and file output,
 * log level, and whether it operates asynchronously.
 */
struct VNE_LOGGING_API LoggerConfig {
    std::string name;                          //!< The name of the logger.
    LogSinkType sink = LogSinkType::eConsole;  //!< The type of log sink to use (console, file, or both).
    std::string console_pattern;               //!< The pattern for formatting log messages in the console.
    std::string file_pattern;                  //!< The pattern for formatting log messages in a file.
    std::string file_path;                     //!< The path to the file where logs will be written, if applicable.
    LogLevel log_level = LogLevel::eInfo;      //!< The log level for filtering messages (e.g., trace, debug, info,
                                               //!< warn, error, fatal).
    LogLevel flush_level = LogLevel::eError;   //!< The log level at which the logger will flush its output.
    bool async = false;                        //!< Flag indicating whether the logger operates asynchronously.
    bool file_append = true;                   //!< If false, the log file is truncated on open (overwrite mode).
};

inline constexpr const char* kDefaultLoggerName = "vertexnova";  //!< Default logger name.

/**
 * @class Logging
 * @brief Provides setup functionality for the logging system.
 *
 * This class handles the setup and configuration of the logging system,
 * including initialization, pattern setup, sink configuration, and macros
 * for logging operations.
 */
class VNE_LOGGING_API Logging {
   public:
    /**
     * @brief Initializes the logging system with the specified logger name.
     *
     * This function sets up the logging system for the application. The logger can be configured
     * to operate in either synchronous or asynchronous mode.
     *
     * @param logger_name The name to assign to the logger instance.
     * @param async If true, enables asynchronous logging; otherwise, logging is synchronous. Default is false.
     */
    static void initialize(const std::string& logger_name, bool async = false);

    /**
     * @brief Shuts down the logging system.
     *
     * Cleans up and shuts down the logging system, releasing resources
     * and closing any open log files.
     */
    static void shutdown();

    /**
     * @brief Flushes every registered logger without shutting down.
     *
     * Use before crash dumps, GPU device-lost handling, or opening an in-app log viewer.
     */
    static void flush();

    /**
     * @brief Flushes a single named logger without shutting down.
     *
     * @param logger_name The logger to flush.
     */
    static void flush(const std::string& logger_name);

    /**
     * @brief Retrieves the LogManager instance.
     *
     * Returns a copy of the shared pointer under lock. Null when logging has
     * not been initialized (or after shutdown).
     *
     * @return A shared pointer to the LogManager, or nullptr.
     */
    static std::shared_ptr<LogManager> getLogManager();

    /**
     * @brief Retrieves a logger by name.
     *
     * This function returns a shared pointer to the logger instance
     * associated with the given name. If the logger does not exist,
     * a null pointer is returned.
     *
     * @param name The name of the logger to retrieve.
     * @return A shared pointer to the logger instance, or null if not found.
     */
    static std::shared_ptr<ILogger> getLogger(const std::string& name);

    /**
     * @brief Checks if a specific logger is configured for asynchronous operation.
     *
     * This function returns whether the specified logger is configured for async logging.
     *
     * @param logger_name The name of the logger to check.
     * @return true if the logger is async, false if it's sync or doesn't exist.
     */
    static bool isLoggerAsync(const std::string& logger_name);

    /**
     * @brief Adds a console sink to the logger.
     *
     * This function configures the specified logger to output log messages
     * to the console.
     *
     * @param logger_name The name of the logger to which the console sink will be added.
     */
    static void addConsoleSink(const std::string& logger_name);

    /**
     * @brief Adds a file sink to the logger.
     *
     * This function configures the specified logger to write log messages
     * to the given file.
     *
     * @param logger_name The name of the logger to which the file sink will be added.
     * @param file The name of the file where logs will be written.
     * @param append If true (default), opens the log file in append mode; if false,
     *                 truncates/overwrites the file on open.
     */
    static void addFileSink(const std::string& logger_name, const std::string& file, bool append = true);

    /**
     * @brief Sets the console pattern for the logger.
     *
     * This function configures the specified logger to use the given pattern
     * for formatting log messages output to the console.
     *
     * @param logger_name The name of the logger for which to set the console pattern.
     * @param pattern The pattern to be used for formatting console log messages.
     */
    static void setConsolePattern(const std::string& logger_name, const std::string& pattern);

    /**
     * @brief Sets the file pattern for the logger.
     *
     * This function configures the specified logger to use the given pattern
     * for formatting log messages written to a file.
     *
     * @param logger_name The name of the logger for which to set the file pattern.
     * @param pattern The pattern to be used for formatting file log messages.
     */
    static void setFilePattern(const std::string& logger_name, const std::string& pattern);

    /**
     * @brief Sets the log level for the logger.
     *
     * This function configures the specified logger to use the given log level.
     *
     * @param logger_name The name of the logger for which to set the log level.
     * @param level The log level to be set for the logger.
     */
    static void setLogLevel(const std::string& logger_name, LogLevel level);

    /**
     * @brief Sets the flush level for the logger.
     *
     * This function configures the specified logger to use the given flush level.
     *
     * @param logger_name The name of the logger for which to set the flush level.
     * @param level The flush level to be set for the logger.
     */
    static void setFlushLevel(const std::string& logger_name, LogLevel level);

    /**
     * @brief Gets the platform-specific log directory (delegates to getPlatformSpecificLogDirectory).
     * @return The path to the log directory, "logs" as a relative desktop fallback, or "" when
     *         the platform requires setAppLogDirectory (Android / visionOS / Web).
     */
    static std::string getLogDirectory();

    /**
     * @brief Sets the log directory provided by the application.
     *
     * Mobile platforms (iOS, visionOS, Android) have sandboxed filesystems
     * that require platform APIs to resolve the correct writable path at
     * runtime. Call this before configureLogger() with the path obtained
     * from the platform:
     *
     * iOS/visionOS (Swift):
     * @code
     *   let dir = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
     *       .appendingPathComponent("logs").path
     *   VneLogging.setAppLogDirectory(dir)
     * @endcode
     *
     * Android (JNI):
     * @code
     *   jstring jpath = (jstring)env->CallObjectMethod(context, getFilesDirMethod);
     *   std::string path = std::string(env->GetStringUTFChars(jpath, nullptr)) + "/logs";
     *   vne::log::Logging::setAppLogDirectory(path);
     * @endcode
     *
     * @param path Absolute writable path for log files. Empty string resets to auto-detection.
     *
     * @note The stored path is mutex-guarded. Prefer calling during startup before
     *       configureLogger so file sinks resolve against the intended directory.
     */
    static void setAppLogDirectory(const std::string& path);

    /**
     * @brief Gets platform-specific log directory with enhanced mobile support.
     *
     * Returns the app-provided directory (set via setAppLogDirectory) if one
     * has been set. Otherwise falls back to platform conventions:
     * - Windows: AppData\Local\VertexNova\logs
     * - macOS: ~/Library/Logs/VertexNova
     * - Linux: ~/.local/share/VertexNova/logs (XDG compliant)
     * - iOS: ~/Documents/VertexNova/logs (simulator only; use setAppLogDirectory on device)
     * - visionOS / Android / Web: returns "" (use setAppLogDirectory)
     *
     * @return The platform-specific path to the log directory, or "" if unavailable.
     */
    static std::string getPlatformSpecificLogDirectory();

    /**
     * @brief Builds a log file path under the platform (or app) log directory.
     *
     * Joins getPlatformSpecificLogDirectory() with @p filename. Does not create
     * directories — FileLogSink / configureLogger create parents when the file opens.
     *
     * Typical engine usage after setAppLogDirectory on mobile:
     * @code
     *   LoggerConfig cfg = Logging::defaultLoggerConfig();
     *   cfg.sink = LogSinkType::eBoth;
     *   cfg.file_path = Logging::defaultLogFilePath("vnerhi_sample.log");
     *   Logging::configureLogger(cfg);
     * @endcode
     *
     * @param filename Log file name (not a directory). Default is "vne.log".
     * @return Full path, or "" if no log directory is available / filename is empty.
     */
    static std::string defaultLogFilePath(const std::string& filename = "vne.log");

    /**
     * @brief Ensures the log directory exists, creating it if necessary.
     *
     * Creates the specified log directory and all parent directories if they don't exist.
     * Provides error handling and logging for directory creation failures.
     *
     * @param log_dir The path to the log directory to ensure exists.
     * @return True if the directory exists or was successfully created, false otherwise.
     */
    static bool ensureLogDirectoryExists(const std::string& log_dir);

    /**
     * @brief Creates a logging folder.
     *
     * Creates a folder for storing log files within the specified base
     * directory and returns the full path to the created log file.
     *
     * @param base_dir The base directory for the logging folder.
     * @param filename The name of the log file.
     * @return The full path to the created log file.
     */
    static std::string createLoggingFolder(const std::string& base_dir, const std::string& filename);

    /**
     * @brief Returns a default logger configuration.
     *
     * Console-only by default. On platforms with a known log directory, sets
     * file_path to defaultLogFilePath("vne.log") as a hint for callers that later
     * switch sink to eFile / eBoth. Does not create directories.
     *
     * @return A LoggerConfig struct with default values.
     */
    static LoggerConfig defaultLoggerConfig();

    /**
     * @brief Configures a logger in a single step.
     *
     * Builds the logger (sinks, patterns, levels) privately, then publishes it
     * atomically. Reconfiguration replaces the previous logger without a window
     * where macros see an empty or half-configured logger.
     *
     * When sink is eFile or eBoth and file_path is empty, resolves
     * defaultLogFilePath("vne.log"). If still empty (mobile without
     * setAppLogDirectory), the file sink is skipped; eBoth still gets console.
     *
     * @param cfg The logger configuration struct specifying all options.
     */
    static void configureLogger(const LoggerConfig& cfg);

   private:
    static std::shared_ptr<LogManager> ensureLogManager();

    static std::shared_ptr<LogManager> s_log_manager;  //!< The LogManager instance for managing logging operations.
    static std::string s_app_log_dir;                  //!< App-provided log directory (set via setAppLogDirectory).
};

}  // namespace vne::log

// Macros for creating and using loggers

/**
 * @def CREATE_VNE_LOGGER_CATEGORY(name)
 * @brief Macro to create a constant logger category.
 *
 * This macro creates a constant `VNE_LOGGER_CATEGORY` based on the provided `name`.
 * The category is used as metadata for log messages and helps to organize and filter logs.
 * It is completely separate from the logger name, which determines which configured
 * logger (with its settings) will handle the message.
 *
 * @param name The name of the logger category.
 */
#define CREATE_VNE_LOGGER_CATEGORY(name) constexpr const char* VNE_LOGGER_CATEGORY = name;

/**
 * @def VNE_FUNCTION_NAME
 * @brief Macro to get the current function name.
 *
 * This macro provides a standard way to retrieve the name of the current
 * function. It uses different compiler-specific macros depending on the
 * platform.
 */
#ifndef VNE_FUNCTION_NAME
#ifdef WIN32  // WINDOWS
#define VNE_FUNCTION_NAME __FUNCTION__
#else  //*NIX
#define VNE_FUNCTION_NAME __func__
#endif
#endif

/**
 * @def VNE_LOG_IMPL(LOGGER, CATEGORY, LEVEL)
 * @brief General logging preprocessor macro with explicit logger.
 *
 * Looks up the logger once and skips all work (including evaluation of streamed
 * arguments) when the level is disabled. This is a statement, not an expression.
 * Uses a for-init form so unbraced `if (cond) VNE_LOG_INFO << ...; else ...;`
 * does not trigger `-Wdangling-else`.
 *
 * @param LOGGER The name of the logger to use.
 * @param CATEGORY The category for the log message.
 * @param LEVEL The severity level to log at.
 */
#define VNE_LOG_IMPL(LOGGER, CATEGORY, LEVEL)                                                               \
    for (auto vne_log_ptr_ = ::vne::log::LoggerController::getLoggerIfEnabled(LOGGER, LEVEL); vne_log_ptr_; \
         vne_log_ptr_.reset())                                                                              \
    ::vne::log::LogStream(std::move(vne_log_ptr_),                                                          \
                          CATEGORY,                                                                         \
                          LEVEL,                                                                            \
                          ::vne::log::TimeStampType::eLocal,                                                \
                          __FILE__,                                                                         \
                          VNE_FUNCTION_NAME,                                                                \
                          __LINE__)

// Logger + Category macros (LC = Logger + Category)
#define VNE_LOG_TRACE_LC(LOGGER, CATEGORY) VNE_LOG_IMPL(LOGGER, CATEGORY, ::vne::log::LogLevel::eTrace)
#define VNE_LOG_DEBUG_LC(LOGGER, CATEGORY) VNE_LOG_IMPL(LOGGER, CATEGORY, ::vne::log::LogLevel::eDebug)
#define VNE_LOG_INFO_LC(LOGGER, CATEGORY) VNE_LOG_IMPL(LOGGER, CATEGORY, ::vne::log::LogLevel::eInfo)
#define VNE_LOG_WARN_LC(LOGGER, CATEGORY) VNE_LOG_IMPL(LOGGER, CATEGORY, ::vne::log::LogLevel::eWarn)
#define VNE_LOG_ERROR_LC(LOGGER, CATEGORY) VNE_LOG_IMPL(LOGGER, CATEGORY, ::vne::log::LogLevel::eError)
#define VNE_LOG_FATAL_LC(LOGGER, CATEGORY) VNE_LOG_IMPL(LOGGER, CATEGORY, ::vne::log::LogLevel::eFatal)

// Logger-only macros (L = Logger, uses VNE_LOGGER_CATEGORY from CREATE_VNE_LOGGER_CATEGORY)
#define VNE_LOG_TRACE_L(LOGGER) VNE_LOG_TRACE_LC(LOGGER, VNE_LOGGER_CATEGORY)
#define VNE_LOG_DEBUG_L(LOGGER) VNE_LOG_DEBUG_LC(LOGGER, VNE_LOGGER_CATEGORY)
#define VNE_LOG_INFO_L(LOGGER) VNE_LOG_INFO_LC(LOGGER, VNE_LOGGER_CATEGORY)
#define VNE_LOG_WARN_L(LOGGER) VNE_LOG_WARN_LC(LOGGER, VNE_LOGGER_CATEGORY)
#define VNE_LOG_ERROR_L(LOGGER) VNE_LOG_ERROR_LC(LOGGER, VNE_LOGGER_CATEGORY)
#define VNE_LOG_FATAL_L(LOGGER) VNE_LOG_FATAL_LC(LOGGER, VNE_LOGGER_CATEGORY)

// Default logger macros (uses kDefaultLoggerName)
#define VNE_LOG_TRACE VNE_LOG_TRACE_L(::vne::log::kDefaultLoggerName)
#define VNE_LOG_DEBUG VNE_LOG_DEBUG_L(::vne::log::kDefaultLoggerName)
#define VNE_LOG_INFO VNE_LOG_INFO_L(::vne::log::kDefaultLoggerName)
#define VNE_LOG_WARN VNE_LOG_WARN_L(::vne::log::kDefaultLoggerName)
#define VNE_LOG_ERROR VNE_LOG_ERROR_L(::vne::log::kDefaultLoggerName)
#define VNE_LOG_FATAL VNE_LOG_FATAL_L(::vne::log::kDefaultLoggerName)
