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

#include "log_queue_worker.h"

namespace {

constexpr size_t kBatchSize = 32;  //!< Number of messages to process per batch

}  // namespace

namespace vne {  // Outer namespace
namespace log {  // Inner namespace

LogQueueWorker::LogQueueWorker(LogQueue& queue)
    : queue_(queue)
    , running_(false) {}

LogQueueWorker::~LogQueueWorker() {
    stop();
}

void LogQueueWorker::start() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        return;  // Already running
    }
    worker_thread_ = std::thread(&LogQueueWorker::run, this);
}

void LogQueueWorker::stop() {
    if (!worker_thread_.joinable()) {
        return;
    }

    // Stop marker: FIFO drain of everything enqueued before this task.
    queue_.push(LogTask::makeStop());
    worker_thread_.join();
}

void LogQueueWorker::run() {
    while (running_.load(std::memory_order_acquire)) {
        auto batch = queue_.drain(kBatchSize);

        for (auto& log_task : batch) {
            log_task.run(&running_);
            // Stop may have cleared running_; finish the batch so earlier
            // co-drained tasks still execute, then the while-condition exits.
        }
    }
}

}  // namespace log
}  // namespace vne
