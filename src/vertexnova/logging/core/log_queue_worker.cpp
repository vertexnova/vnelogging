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

    // Push a stop marker. The worker drains every task before this marker,
    // then clears running_ and exits. FIFO ordering guarantees no messages
    // enqueued before stop() are lost.
    queue_.push([this]() { running_.store(false, std::memory_order_release); });
    worker_thread_.join();
}

void LogQueueWorker::run() {
    while (running_.load(std::memory_order_acquire)) {
        // Drain multiple tasks at once to reduce lock contention
        auto batch = queue_.drain(kBatchSize);

        // Execute all tasks in the batch. Only this thread ever runs tasks.
        for (auto& log_task : batch) {
            if (log_task) {
                log_task();
            }
            // Stop marker may have cleared running_; finish the current batch
            // so any tasks that arrived before the marker still run.
            if (!running_.load(std::memory_order_acquire)) {
                // Drain remaining tasks that were pulled with the stop marker
                // in this same batch — already covered by continuing the loop.
                // After the batch finishes, the while-condition exits.
            }
        }
    }
}

}  // namespace log
}  // namespace vne
