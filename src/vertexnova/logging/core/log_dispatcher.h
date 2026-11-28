#pragma once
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

#include "vertexnova/logging/export.h"

#include "log_sink.h"
#include "log_queue.h"
#include "log_queue_worker.h"
#include "log_formatter.h"

#include <memory>
#include <vector>

/**
 * @file log_dispatcher.h
 *
 * @brief Dispatches log messages to configured log_sinks.
 *
 * The LogDispatcher class manages the dispatching of log messages to
 * registered log sinks. It uses a queue and a worker thread to asynchronously
 * process log messages, ensuring efficient logging without blocking the main
 * application thread.
 *
 * @see ILogSink
 * @see LogQueue
 * @see LogQueueWorker
 */

namespace vne::log {

class VNE_LOGGING_API LogDispatcher {
   public:
    /**
     * @brief Constructs a LogDispatcher instance.
     */
    LogDispatcher();

    /**
     * @brief Destructs the LogDispatcher instance.
     *
     * Stops the log queue worker and ensures all pending log messages
     * are flushed before destruction.
     */
    ~LogDispatcher();

    /**
     * @brief Dispatches a log message to all registered log_sinks.
     *
     * @param log_sinks The collection of log sinks to which the message should be dispatched.
     * @param name The category name for the log message.
     * @param level The log level of the message.
     * @param time_stamp_type The type of timestamp to generate.
     *                        This specifies whether the timestamp should be in local time or UTC.
     * @param message The message content to log.
     * @param file The file name where the log was generated.
     * @param function The function name where the log was generated.
     * @param line The line number where the log was generated.
     * @param capture Optional producer snapshot (time + thread ID) so `%x` / `%t`
     *                reflect the calling thread rather than the worker. Pass an
     *                empty LogCapture{} only when those tokens are unused.
     *
     * @note Parameters are taken by value to enable move semantics for better performance.
     */
    void dispatch(const std::vector<std::unique_ptr<ILogSink>>& log_sinks,
                  std::string name,
                  LogLevel level,
                  TimeStampType time_stamp_type,
                  std::string message,
                  std::string file,
                  std::string function,
                  uint32_t line,
                  LogCapture capture = {});

    /**
     * @brief Drains the queue and fully flushes every sink.
     *
     * @param log_sinks The collection of log sinks to flush.
     */
    void flush(const std::vector<std::unique_ptr<ILogSink>>& log_sinks);

    /**
     * @brief Drains the queue and flushes the stream matching the given level.
     *
     * @param log_sinks The collection of log sinks to flush.
     * @param level The level that triggered the flush — forwarded to each sink
     *              so only the relevant output stream is flushed.
     */
    void flush(const std::vector<std::unique_ptr<ILogSink>>& log_sinks, LogLevel level);

   private:
    // Deleted copy constructor and assignment operator
    LogDispatcher(const LogDispatcher&) = delete;
    LogDispatcher& operator=(const LogDispatcher&) = delete;

   private:
    LogQueue log_queue_;               //!< Queue for storing log tasks.
    LogQueueWorker log_queue_worker_;  //!< Worker for processing log tasks.
};

}  // namespace vne::log
