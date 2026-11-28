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
    // Capture a pointer to the sinks vector. Safe because AsyncLogger owns both
    // the dispatcher and the sinks, and flush/stop drain the queue before sinks
    // are destroyed.
    log_queue_.push([&log_sinks,
                     name = std::move(name),
                     level,
                     time_stamp_type,
                     message = std::move(message),
                     file = std::move(file),
                     function = std::move(function),
                     line,
                     capture = std::move(capture)]() mutable {
        // Install producer snapshot so %x / %t reflect the calling thread.
        ScopedLogCapture guard(std::move(capture));
        for (auto& sink : log_sinks) {
            sink->log(name, level, time_stamp_type, message, file, function, line);
        }
    });
}

void LogDispatcher::flush(const std::vector<std::unique_ptr<ILogSink>>& log_sinks) {
    // Push a flush marker. FIFO ordering guarantees every earlier message has
    // already been written by the worker before the marker runs. The worker
    // (and only the worker) touches the sinks.
    auto promise = std::make_shared<std::promise<void>>();
    auto future = promise->get_future();

    log_queue_.push([&log_sinks, promise]() {
        for (auto& sink : log_sinks) {
            sink->flush();
        }
        promise->set_value();
    });

    future.wait();
}

void LogDispatcher::flush(const std::vector<std::unique_ptr<ILogSink>>& log_sinks, LogLevel level) {
    auto promise = std::make_shared<std::promise<void>>();
    auto future = promise->get_future();

    log_queue_.push([&log_sinks, level, promise]() {
        for (auto& sink : log_sinks) {
            sink->flush(level);
        }
        promise->set_value();
    });

    future.wait();
}

}  // namespace log
}  // namespace vne
