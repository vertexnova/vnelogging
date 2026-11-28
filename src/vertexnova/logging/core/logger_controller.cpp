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

#include "logger_controller.h"

#include <mutex>

namespace vne {
namespace log {

LoggerController::Registry& LoggerController::getRegistry() {
    static Registry s_registry;
    return s_registry;
}

std::shared_mutex& LoggerController::getMutex() {
    static std::shared_mutex s_mutex;
    return s_mutex;
}

std::shared_ptr<ILogger> LoggerController::registerLogger(std::shared_ptr<ILogger> logger) {
    if (!logger) {
        return nullptr;
    }

    const std::string name = logger->getName();
    std::shared_ptr<ILogger> previous;
    {
        std::unique_lock lock(getMutex());
        auto& registry = getRegistry();
        auto it = registry.find(name);
        if (it != registry.end()) {
            previous = std::move(it->second);
            it->second = std::move(logger);
        } else {
            registry.emplace(name, std::move(logger));
        }
    }
    return previous;
}

std::shared_ptr<ILogger> LoggerController::unregisterLogger(std::string_view logger_name) {
    std::shared_ptr<ILogger> removed;
    {
        std::unique_lock lock(getMutex());
        auto& registry = getRegistry();
        auto it = registry.find(logger_name);
        if (it == registry.end()) {
            return nullptr;
        }
        removed = std::move(it->second);
        registry.erase(it);
    }
    return removed;
}

std::shared_ptr<ILogger> LoggerController::unregisterLogger(std::string_view logger_name,
                                                            const std::shared_ptr<ILogger>& expected) {
    if (!expected) {
        return nullptr;
    }
    std::shared_ptr<ILogger> removed;
    {
        std::unique_lock lock(getMutex());
        auto& registry = getRegistry();
        auto it = registry.find(logger_name);
        if (it == registry.end() || it->second != expected) {
            return nullptr;
        }
        removed = std::move(it->second);
        registry.erase(it);
    }
    return removed;
}

void LoggerController::unregisterAllLoggers() {
    std::unique_lock lock(getMutex());
    getRegistry().clear();
}

std::shared_ptr<ILogger> LoggerController::getLogger(std::string_view logger_name) {
    std::shared_lock lock(getMutex());
    auto& registry = getRegistry();
    auto it = registry.find(logger_name);
    return (it != registry.end()) ? it->second : nullptr;
}

std::shared_ptr<ILogger> LoggerController::getLoggerIfEnabled(std::string_view logger_name, LogLevel level) {
    std::shared_lock lock(getMutex());
    auto& registry = getRegistry();
    auto it = registry.find(logger_name);
    if (it == registry.end() || !it->second) {
        return nullptr;
    }
    // Check level before copying shared_ptr — disabled levels stay allocation-free.
    if (level < it->second->getCurrentLogLevel()) {
        return nullptr;
    }
    return it->second;
}

std::vector<std::string> LoggerController::getLoggerNames() {
    std::shared_lock lock(getMutex());
    std::vector<std::string> names;
    names.reserve(getRegistry().size());
    for (const auto& entry : getRegistry()) {
        names.push_back(entry.first);
    }
    return names;
}

void LoggerController::flushAll() {
    // Snapshot under shared lock, then flush outside so sink I/O does not hold it.
    std::vector<std::shared_ptr<ILogger>> snapshot;
    {
        std::shared_lock lock(getMutex());
        snapshot.reserve(getRegistry().size());
        for (const auto& entry : getRegistry()) {
            snapshot.push_back(entry.second);
        }
    }
    for (const auto& logger : snapshot) {
        if (logger) {
            logger->flush();
        }
    }
}

}  // namespace log
}  // namespace vne
