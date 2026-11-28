/* ---------------------------------------------------------------------
 * Copyright (c) 2024 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   MAY-2024
 *
 * Autodoc:   yes
 * ----------------------------------------------------------------------
 */

#include "log_dispatcher.h"

#include <future>

namespace vne {  // Outer namespace
namespace log {  // Inner namespace

LogDispatcher::LogDispatcher()
    : log_queue_worker_(log_queue_) {
    log_queue_worker_.start();
}

LogDispatcher::~LogDispatcher() {
    log_queue_worker_.stop();
}

void LogDispatcher::dispatch(const std::vector<std::unique_ptr<ILogSink>>& log_sinks,
                             std::string name,
                             LogLevel level,
                             TimeStampType time_stamp_type,
                             std::string message,
                             std::string file,
                             std::string function,
                             uint32_t line,
                             LogCapture capture) {
    // Pointer to sinks is safe: AsyncLogger owns dispatcher + sinks; flush/stop
    // drain the queue before sinks are destroyed.
    log_queue_.push(LogTask::makeMessage(&log_sinks,
                                         std::move(name),
                                         level,
                                         time_stamp_type,
                                         std::move(message),
                                         std::move(file),
                                         std::move(function),
                                         line,
                                         std::move(capture)));
}

void LogDispatcher::flush(const std::vector<std::unique_ptr<ILogSink>>& log_sinks) {
    auto promise = std::make_shared<std::promise<void>>();
    auto future = promise->get_future();
    log_queue_.push(LogTask::makeFlush(&log_sinks, std::move(promise)));
    future.wait();
}

void LogDispatcher::flush(const std::vector<std::unique_ptr<ILogSink>>& log_sinks, LogLevel level) {
    auto promise = std::make_shared<std::promise<void>>();
    auto future = promise->get_future();
    log_queue_.push(LogTask::makeFlushLevel(&log_sinks, level, std::move(promise)));
    future.wait();
}

}  // namespace log
}  // namespace vne
