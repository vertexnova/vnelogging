#pragma once
/* ---------------------------------------------------------------------
 * Copyright (c) 2024 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   November 2026
 *
 * Autodoc:   yes
 * ----------------------------------------------------------------------
 */

#include "vertexnova/logging/export.h"

#include "log_formatter.h"
#include "log_level.h"
#include "log_sink.h"
#include "time_stamp.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vne::log {

/**
 * @brief Concrete async work item (avoids per-message std::function heap alloc on the hot path).
 *
 * Message tasks carry strings + LogCapture by value. Flush/Stop/Invoke cover control plane
 * and unit tests. Only the worker thread calls run().
 */
struct VNE_LOGGING_API LogTask {
    enum class Type : std::uint8_t { Message, Flush, FlushLevel, Stop, Invoke };

    Type type = Type::Invoke;

    const std::vector<std::unique_ptr<ILogSink>>* sinks = nullptr;
    std::string category;
    std::string message;
    std::string file;
    std::string function;
    LogLevel level = LogLevel::eInfo;
    TimeStampType time_stamp_type = TimeStampType::eLocal;
    std::uint32_t line = 0;
    LogCapture capture{};
    std::shared_ptr<std::promise<void>> completion;
    // Heap only for test/control Invoke tasks — Message/Flush/Stop stay free of std::function.
    std::unique_ptr<std::function<void()>> invoke;

    static LogTask makeMessage(const std::vector<std::unique_ptr<ILogSink>>* log_sinks,
                               std::string category_name,
                               LogLevel log_level,
                               TimeStampType stamp_type,
                               std::string msg,
                               std::string file_name,
                               std::string function_name,
                               std::uint32_t line_number,
                               LogCapture log_capture) {
        LogTask task;
        task.type = Type::Message;
        task.sinks = log_sinks;
        task.category = std::move(category_name);
        task.level = log_level;
        task.time_stamp_type = stamp_type;
        task.message = std::move(msg);
        task.file = std::move(file_name);
        task.function = std::move(function_name);
        task.line = line_number;
        task.capture = std::move(log_capture);
        return task;
    }

    static LogTask makeFlush(const std::vector<std::unique_ptr<ILogSink>>* log_sinks,
                             std::shared_ptr<std::promise<void>> done) {
        LogTask task;
        task.type = Type::Flush;
        task.sinks = log_sinks;
        task.completion = std::move(done);
        return task;
    }

    static LogTask makeFlushLevel(const std::vector<std::unique_ptr<ILogSink>>* log_sinks,
                                  LogLevel flush_level,
                                  std::shared_ptr<std::promise<void>> done) {
        LogTask task;
        task.type = Type::FlushLevel;
        task.sinks = log_sinks;
        task.level = flush_level;
        task.completion = std::move(done);
        return task;
    }

    static LogTask makeStop() {
        LogTask task;
        task.type = Type::Stop;
        return task;
    }

    static LogTask makeInvoke(std::function<void()> fn) {
        LogTask task;
        task.type = Type::Invoke;
        task.invoke = std::make_unique<std::function<void()>>(std::move(fn));
        return task;
    }

    void run(std::atomic<bool>* running = nullptr) {
        switch (type) {
            case Type::Stop:
                if (running) {
                    running->store(false, std::memory_order_release);
                }
                break;
            case Type::Invoke:
                if (invoke && *invoke) {
                    (*invoke)();
                }
                break;
            case Type::Message:
                if (sinks) {
                    ScopedLogCapture guard(std::move(capture));
                    for (auto& sink : *sinks) {
                        sink->log(category, level, time_stamp_type, message, file, function, line);
                    }
                }
                break;
            case Type::Flush:
                if (sinks) {
                    for (auto& sink : *sinks) {
                        sink->flush();
                    }
                }
                if (completion) {
                    completion->set_value();
                }
                break;
            case Type::FlushLevel:
                if (sinks) {
                    for (auto& sink : *sinks) {
                        sink->flush(level);
                    }
                }
                if (completion) {
                    completion->set_value();
                }
                break;
        }
    }
};

}  // namespace vne::log
