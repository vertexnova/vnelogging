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

#include "logger.h"
#include "log_level.h"

#include <memory>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

/**
 * @file logger_controller.h
 * @brief Definition of the LoggerController class for managing logging instances.
 *
 * This file provides the declaration of the LoggerController class,
 * which allows registration, retrieval, and management of logger instances
 * within a thread-safe environment using a singleton pattern.
 */

namespace vne::log {

/**
 * @brief Heterogeneous hash for string / string_view map keys (C++20).
 *
 * Enables O(1) logger lookup from a `const char*` / `string_view` without
 * allocating a temporary `std::string` on the hot path.
 */
struct TransparentStringHash {
    using is_transparent = void;

    [[nodiscard]] std::size_t operator()(std::string_view sv) const noexcept {
        return std::hash<std::string_view>{}(sv);
    }

    [[nodiscard]] std::size_t operator()(const std::string& s) const noexcept {
        return std::hash<std::string_view>{}(s);
    }

    [[nodiscard]] std::size_t operator()(const char* s) const noexcept { return std::hash<std::string_view>{}(s); }
};

/**
 * @brief The LoggerController class manages logger instances in a thread-safe manner.
 *
 * Provides static methods to register, retrieve, and unregister logger instances.
 * Lookups use a shared mutex so concurrent readers (render / physics / audio threads)
 * do not serialize on every VNE_LOG_* call.
 */
class VNE_LOGGING_API LoggerController {
   public:
    /**
     * @brief Registers a logger instance with the controller.
     *
     * Inserts or replaces by logger name. Any previously registered logger with
     * the same name is returned so the caller can flush it outside the lock.
     *
     * @param logger A shared pointer to the logger instance to register.
     * @return The previous logger with the same name, or nullptr.
     */
    static std::shared_ptr<ILogger> registerLogger(std::shared_ptr<ILogger> logger);

    /**
     * @brief Unregisters a logger instance by its name.
     *
     * @param logger_name The name of the logger instance to unregister.
     * @return The removed logger, or nullptr if not found.
     */
    static std::shared_ptr<ILogger> unregisterLogger(std::string_view logger_name);

    /**
     * @brief Unregisters a logger only if the registry still holds @p expected.
     *
     * Prevents an older LogManager from removing a replacement published under
     * the same name.
     *
     * @param logger_name The logger name.
     * @param expected The logger instance that must still be registered.
     * @return The removed logger, or nullptr if missing or already replaced.
     */
    static std::shared_ptr<ILogger> unregisterLogger(std::string_view logger_name,
                                                     const std::shared_ptr<ILogger>& expected);

    /**
     * @brief Unregisters all registered loggers.
     */
    static void unregisterAllLoggers();

    /**
     * @brief Retrieves a logger instance by its name.
     *
     * @param logger_name The name of the logger instance to retrieve.
     * @return A shared pointer to the logger instance, or nullptr if not found.
     */
    static std::shared_ptr<ILogger> getLogger(std::string_view logger_name);

    /**
     * @brief Returns the logger if it exists and @p level is enabled.
     *
     * Checks the level under a shared lock before copying the shared_ptr, so
     * disabled levels incur no heap allocation and no atomic refcount traffic.
     *
     * @param logger_name The logger name.
     * @param level The level of the pending log line.
     * @return The logger, or nullptr when missing or level is disabled.
     */
    static std::shared_ptr<ILogger> getLoggerIfEnabled(std::string_view logger_name, LogLevel level);

    /**
     * @brief Retrieves the names of all registered loggers.
     *
     * @return A vector of strings containing the names of all registered loggers.
     */
    static std::vector<std::string> getLoggerNames();

    /**
     * @brief Flushes every registered logger.
     *
     * Used by VNE_LOG_FATAL and Logging::flush() so pending async lines reach disk.
     */
    static void flushAll();

   private:
    LoggerController() = delete;

    using Registry = std::unordered_map<std::string, std::shared_ptr<ILogger>, TransparentStringHash, std::equal_to<>>;

    static Registry& getRegistry();
    static std::shared_mutex& getMutex();
};

}  // namespace vne::log
