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

#include <vertexnova/logging/logging.h>

#include "core/async_logger.h"
#include "core/console_log_sink.h"
#include "core/file_log_sink.h"
#include "core/log_level.h"
#include "core/sync_logger.h"
#include "core/time_stamp.h"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <string>

#ifndef VNE_PLATFORM_WEB
#include <filesystem>
#endif

namespace {

//==============================================================================
// Platform-specific path helpers
//==============================================================================

/**
 * @brief Gets the home directory for the current user.
 * @return Home directory path, or empty string if not found.
 */
std::string getHomeDirectory() {
#if defined(VNE_PLATFORM_WIN) || defined(_WIN32)
    if (const char* userprofile = std::getenv("USERPROFILE")) {
        return std::string(userprofile);
    }
#else
    if (const char* home = std::getenv("HOME")) {
        return std::string(home);
    }
#endif
    return "";
}

/**
 * @brief Gets the platform-specific path separator.
 * @return Path separator ("/" or "\\").
 */
constexpr const char* getPathSeparator() {
#if defined(VNE_PLATFORM_WIN) || defined(_WIN32)
    return "\\";
#else
    return "/";
#endif
}

/**
 * @brief Creates directories recursively (portable).
 * @param path The directory path to create.
 * @return True if successful or directory already exists.
 */
bool createDirectories(const std::string& path) {
#ifdef VNE_PLATFORM_WEB
    (void)path;
    return true;  // No filesystem on web
#else
    try {
        if (path.empty()) {
            return false;
        }
        if (std::filesystem::exists(path)) {
            return true;
        }
        return std::filesystem::create_directories(path);
    } catch (...) {
        return false;
    }
#endif
}

std::string joinLogPath(const std::string& dir, const std::string& filename) {
    if (dir.empty() || filename.empty()) {
        return "";
    }
#ifndef VNE_PLATFORM_WEB
    return (std::filesystem::path(dir) / filename).string();
#else
    return dir + getPathSeparator() + filename;
#endif
}

std::mutex& loggingMutex() {
    static std::mutex s_mutex;
    return s_mutex;
}

}  // namespace

namespace vne::log {

//==============================================================================
// Static member initialization
//==============================================================================

std::shared_ptr<LogManager> Logging::s_log_manager = nullptr;
std::string Logging::s_app_log_dir;

//==============================================================================
// Core logging functions
//==============================================================================

std::shared_ptr<LogManager> Logging::ensureLogManager() {
    std::lock_guard<std::mutex> lock(loggingMutex());
    if (!s_log_manager) {
        s_log_manager = std::make_shared<LogManager>();
    }
    return s_log_manager;
}

std::shared_ptr<LogManager> Logging::getLogManager() {
    std::lock_guard<std::mutex> lock(loggingMutex());
    return s_log_manager;
}

std::shared_ptr<ILogger> Logging::getLogger(const std::string& name) {
    std::shared_ptr<LogManager> manager;
    {
        std::lock_guard<std::mutex> lock(loggingMutex());
        manager = s_log_manager;
    }
    if (!manager) {
        return nullptr;
    }
    return manager->getLogger(name);
}

void Logging::initialize(const std::string& name, bool async) {
    ensureLogManager()->createLogger(name, async);
}

void Logging::shutdown() {
    std::shared_ptr<LogManager> manager;
    {
        std::lock_guard<std::mutex> lock(loggingMutex());
        manager = std::move(s_log_manager);
        s_log_manager.reset();
    }
    // Finalize while callers may still hold shared_ptrs to the manager so
    // workers/files are cleaned even if destruction is deferred.
    if (manager) {
        manager->finalize();
    }
}

void Logging::flush() {
    LoggerController::flushAll();
}

void Logging::flush(const std::string& logger_name) {
    if (auto logger = LoggerController::getLogger(logger_name)) {
        logger->flush();
    }
}

bool Logging::isLoggerAsync(const std::string& logger_name) {
    auto manager = getLogManager();
    if (!manager) {
        return false;
    }
    return manager->isLoggerAsync(logger_name);
}

void Logging::addConsoleSink(const std::string& logger_name) {
    ensureLogManager()->addConsoleSink(logger_name);
}

void Logging::addFileSink(const std::string& logger_name, const std::string& file, bool append) {
    ensureLogManager()->addFileSink(logger_name, file, append);
}

void Logging::setConsolePattern(const std::string& logger_name, const std::string& pattern) {
    ensureLogManager()->setConsolePattern(logger_name, pattern);
}

void Logging::setFilePattern(const std::string& logger_name, const std::string& pattern) {
    ensureLogManager()->setFilePattern(logger_name, pattern);
}

void Logging::setLogLevel(const std::string& logger_name, LogLevel level) {
    ensureLogManager()->setLogLevel(logger_name, level);
}

void Logging::setFlushLevel(const std::string& logger_name, LogLevel level) {
    ensureLogManager()->setFlushLevel(logger_name, level);
}

//==============================================================================
// Configuration functions
//==============================================================================

LoggerConfig Logging::defaultLoggerConfig() {
    LoggerConfig config;
    config.name = kDefaultLoggerName;
    config.console_pattern = "%x [%l] %v";
    config.file_pattern = "%x [%n] [%l] [%!] %v";
    config.log_level = LogLevel::eInfo;
    config.flush_level = LogLevel::eError;
    config.async = false;
    config.sink = LogSinkType::eConsole;

#ifndef VNE_PLATFORM_WEB
    // Hint only — directories are created when a file sink actually opens.
    config.file_path = defaultLogFilePath("vne.log");
#else
    config.file_path = "";
#endif

    return config;
}

void Logging::configureLogger(const LoggerConfig& cfg) {
    auto manager = ensureLogManager();

    // Build the logger privately (sinks + patterns + levels) before publishing
    // so macros never observe an empty or half-configured logger.
    std::shared_ptr<ILogger> logger;
    if (cfg.async) {
        logger = std::make_shared<AsyncLogger>(cfg.name);
    } else {
        logger = std::make_shared<SyncLogger>(cfg.name);
    }

    if (cfg.sink == LogSinkType::eConsole || cfg.sink == LogSinkType::eBoth) {
        auto console_sink = std::make_unique<ConsoleLogSink>();
        if (!cfg.console_pattern.empty()) {
            console_sink->setPattern(cfg.console_pattern);
        }
        logger->addLogSink(std::move(console_sink));
    }

#ifndef VNE_PLATFORM_WEB
    if (cfg.sink == LogSinkType::eFile || cfg.sink == LogSinkType::eBoth) {
        std::string file_path = cfg.file_path;
        if (file_path.empty()) {
            file_path = defaultLogFilePath("vne.log");
        }
        if (!file_path.empty()) {
            // Truncating reopen must wait for the previous logger's pending
            // writes first; replaceLogger flushes too late (after open).
            if (!cfg.file_append) {
                if (auto previous = LoggerController::getLogger(cfg.name)) {
                    previous->flush();
                }
            }
            auto file_sink = std::make_unique<FileLogSink>(file_path, cfg.file_append);
            if (!cfg.file_pattern.empty()) {
                file_sink->setPattern(cfg.file_pattern);
            }
            logger->addLogSink(std::move(file_sink));
        }
        // Empty path (e.g. Android without setAppLogDirectory): skip file sink.
        // eBoth still has console; eFile alone ends up with no sinks.
    }
#endif

    logger->setCurrentLogLevel(cfg.log_level);
    logger->setFlushLevel(cfg.flush_level);

    manager->replaceLogger(std::move(logger));
}

//==============================================================================
// Path utility functions
//==============================================================================

void Logging::setAppLogDirectory(const std::string& path) {
    {
        std::lock_guard<std::mutex> lock(loggingMutex());
        s_app_log_dir = path;
    }
    if (!path.empty()) {
        ensureLogDirectoryExists(path);
    }
}

std::string Logging::getLogDirectory() {
    return getPlatformSpecificLogDirectory();
}

std::string Logging::defaultLogFilePath(const std::string& filename) {
    if (filename.empty()) {
        return "";
    }
    return joinLogPath(getPlatformSpecificLogDirectory(), filename);
}

std::string Logging::getPlatformSpecificLogDirectory() {
    // App-provided path takes priority (required on iOS, visionOS, Android).
    {
        std::lock_guard<std::mutex> lock(loggingMutex());
        if (!s_app_log_dir.empty()) {
            return s_app_log_dir;
        }
    }

    const std::string sep = getPathSeparator();
    const std::string home = getHomeDirectory();

#if defined(VNE_PLATFORM_WIN) || defined(_WIN32)
    if (const char* appdata = std::getenv("LOCALAPPDATA")) {
        return std::string(appdata) + sep + "VertexNova" + sep + "logs";
    }
    if (!home.empty()) {
        return home + sep + "AppData" + sep + "Local" + sep + "VertexNova" + sep + "logs";
    }

#elif defined(VNE_PLATFORM_MACOS)
    if (!home.empty()) {
        return home + "/Library/Logs/VertexNova";
    }

#elif defined(VNE_PLATFORM_IOS)
    // Simulator fallback only. On a real device call setAppLogDirectory() with
    // the path from FileManager.default.urls(for: .documentDirectory, ...).
    if (!home.empty()) {
        return home + "/Documents/VertexNova/logs";
    }

#elif defined(VNE_PLATFORM_VISIONOS) || defined(VNE_PLATFORM_ANDROID) || defined(VNE_PLATFORM_WEB)
    // Sandbox/no-filesystem platforms: file logging requires setAppLogDirectory().
    return "";

#elif defined(VNE_PLATFORM_LINUX)
    if (const char* xdg = std::getenv("XDG_DATA_HOME")) {
        return std::string(xdg) + "/VertexNova/logs";
    }
    if (!home.empty()) {
        return home + "/.local/share/VertexNova/logs";
    }

#endif

    return "logs";
}

bool Logging::ensureLogDirectoryExists(const std::string& log_dir) {
    if (log_dir.empty()) {
        return false;
    }
    return createDirectories(log_dir);
}

std::string Logging::createLoggingFolder(const std::string& base_dir, const std::string& filename) {
    // Generate timestamp folder name
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm timeinfo{};

#if defined(VNE_PLATFORM_WIN) || defined(_WIN32)
    localtime_s(&timeinfo, &time);
#else
    localtime_r(&time, &timeinfo);
#endif

    std::ostringstream ss;
    ss << std::put_time(&timeinfo, "%Y-%m-%d_%H-%M-%S");
    const std::string timestamped_dir = joinLogPath(base_dir, ss.str());

    // Try to create timestamped directory
    if (!timestamped_dir.empty() && createDirectories(timestamped_dir)) {
        return joinLogPath(timestamped_dir, filename);
    }

    // Fallback to base directory
    if (createDirectories(base_dir)) {
        return joinLogPath(base_dir, filename);
    }

    // Final fallback
    return filename;
}

}  // namespace vne::log
