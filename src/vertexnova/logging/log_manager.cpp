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

#include "log_manager.h"
#include "vertexnova/logging/core/sync_logger.h"
#include "vertexnova/logging/core/async_logger.h"
#include "vertexnova/logging/core/logger_controller.h"

#include <utility>
#include <vector>

namespace vne {
namespace log {

LogManager::LogManager() {}

LogManager::~LogManager() {
    finalize();
}

std::shared_ptr<ILogger> LogManager::createLogger(const std::string& logger_name, bool async) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = loggers_.find(logger_name);
    if (it != loggers_.end()) {
        return it->second;
    }
    std::shared_ptr<ILogger> logger;
    if (async) {
        logger = std::make_shared<AsyncLogger>(logger_name);
    } else {
        logger = std::make_shared<SyncLogger>(logger_name);
    }
    loggers_[logger_name] = logger;
    LoggerController::registerLogger(logger);
    return logger;
}

std::shared_ptr<ILogger> LogManager::replaceLogger(std::shared_ptr<ILogger> logger) {
    if (!logger) {
        return nullptr;
    }

    const std::string name = logger->getName();
    std::shared_ptr<ILogger> previous;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = loggers_.find(name);
        if (it != loggers_.end()) {
            previous = std::move(it->second);
            it->second = logger;
        } else {
            loggers_.emplace(name, logger);
        }
    }

    // Publish to the macro lookup table. Returns any previous controller entry.
    auto controller_previous = LoggerController::registerLogger(logger);
    auto to_flush = previous ? previous : controller_previous;
    if (to_flush && to_flush != logger) {
        to_flush->flush();
    }
    return previous ? previous : controller_previous;
}

bool LogManager::isLoggerAsync(const std::string& logger_name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = loggers_.find(logger_name);
    if (it == loggers_.end() || !it->second) {
        return false;
    }
    return dynamic_cast<const AsyncLogger*>(it->second.get()) != nullptr;
}

std::shared_ptr<ILogger> LogManager::getLogger(const std::string& logger_name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = loggers_.find(logger_name);
    if (it != loggers_.end()) {
        return it->second;
    }
    return nullptr;
}

void LogManager::addConsoleSink(const std::string& logger_name) {
    auto logger = getLogger(logger_name);
    if (logger) {
        auto console_sink = std::make_unique<ConsoleLogSink>();
        logger->addLogSink(std::move(console_sink));
    }
}

void LogManager::addFileSink(const std::string& logger_name, const std::string& log_file_path, bool append) {
    auto logger = getLogger(logger_name);
    if (logger) {
        auto file_sink = std::make_unique<FileLogSink>(log_file_path, append);
        logger->addLogSink(std::move(file_sink));
    }
}

void LogManager::setConsolePattern(const std::string& logger_name, const std::string& pattern) {
    auto logger = getLogger(logger_name);
    if (logger) {
        for (auto& sink : logger->getLogSinks()) {
            auto console_sink = dynamic_cast<ConsoleLogSink*>(sink.get());
            if (console_sink) {
                console_sink->setPattern(pattern);
            }
        }
    }
}

void LogManager::setFilePattern(const std::string& logger_name, const std::string& pattern) {
    auto logger = getLogger(logger_name);
    if (logger) {
        for (auto& sink : logger->getLogSinks()) {
            auto file_sink = dynamic_cast<FileLogSink*>(sink.get());
            if (file_sink) {
                file_sink->setPattern(pattern);
            }
        }
    }
}

void LogManager::setLogLevel(const std::string& logger_name, LogLevel level) {
    auto logger = getLogger(logger_name);
    if (logger) {
        logger->setCurrentLogLevel(level);
    }
}

void LogManager::setFlushLevel(const std::string& logger_name, LogLevel level) {
    auto logger = getLogger(logger_name);
    if (logger) {
        logger->setFlushLevel(level);
    }
}

void LogManager::removeLogger(const std::string& logger_name) {
    std::shared_ptr<ILogger> logger;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = loggers_.find(logger_name);
        if (it == loggers_.end()) {
            return;
        }
        logger = std::move(it->second);
        loggers_.erase(it);
    }
    auto controller_logger = LoggerController::unregisterLogger(logger_name);
    auto to_flush = logger ? logger : controller_logger;
    if (to_flush) {
        to_flush->flush();
    }
}

void LogManager::finalize() {
    // Snapshot under lock, then flush/unregister outside.
    std::vector<std::pair<std::string, std::shared_ptr<ILogger>>> snapshot;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        snapshot.reserve(loggers_.size());
        for (auto& logger_pair : loggers_) {
            snapshot.emplace_back(logger_pair.first, std::move(logger_pair.second));
        }
        loggers_.clear();
    }
    for (auto& logger_pair : snapshot) {
        LoggerController::unregisterLogger(logger_pair.first);
        if (logger_pair.second) {
            logger_pair.second->flush();
        }
    }
}

}  // namespace log
}  // namespace vne
