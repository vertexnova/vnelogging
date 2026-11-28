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

#include <memory>

namespace {

constexpr size_t kBatchSize = 32;  //!< Number of messages to process per batch

struct FlushBarrier {
    std::mutex mutex;
    std::condition_variable cv;
    bool done = false;

    void signal() {
        {
            std::lock_guard<std::mutex> lock(mutex);
            done = true;
        }
        cv.notify_all();
    }

    void wait() {
        std::unique_lock<std::mutex> lock(mutex);
        cv.wait(lock, [this] { return done; });
    }
};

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
    std::unique_lock<std::mutex> lock(lifecycle_mutex_);
    if (running_.load(std::memory_order_acquire)) {
        return;
    }
    stop_cv_.wait(lock, [this] { return !worker_active_; });
    if (worker_thread_.joinable()) {
        auto old_thread = std::move(worker_thread_);
        lock.unlock();
        if (old_thread.get_id() != std::this_thread::get_id()) {
            old_thread.join();
        }
        lock.lock();
    }
    running_.store(true, std::memory_order_release);
    worker_active_ = true;
    try {
        worker_thread_ = std::thread(&LogQueueWorker::run, this);
        worker_thread_id_ = worker_thread_.get_id();
    } catch (...) {
        running_.store(false, std::memory_order_release);
        worker_active_ = false;
        stop_cv_.notify_all();
        throw;
    }
}

void LogQueueWorker::stop() {
    std::thread thread_to_join;
    {
        std::unique_lock<std::mutex> lock(lifecycle_mutex_);
        running_.store(false, std::memory_order_release);
        if (worker_thread_id_ == std::this_thread::get_id()) {
            queue_.push([]() {});
            return;
        }
        if (worker_thread_.joinable()) {
            queue_.push([]() {});  // Push a dummy task to wake up the worker thread
            thread_to_join = std::move(worker_thread_);
        } else if (worker_active_) {
            stop_cv_.wait(lock, [this] { return !worker_active_; });
        }
    }
    if (thread_to_join.joinable()) {
        thread_to_join.join();
    }
}

void LogQueueWorker::flush() {
    std::shared_ptr<FlushBarrier> barrier;
    {
        std::unique_lock<std::mutex> lock(lifecycle_mutex_);
        if (worker_active_) {
            if (worker_thread_id_ == std::this_thread::get_id()) {
                return;
            }
            if (running_.load(std::memory_order_acquire)) {
                barrier = std::make_shared<FlushBarrier>();
                queue_.push([barrier]() { barrier->signal(); });
            } else {
                stop_cv_.wait(lock, [this] { return !worker_active_; });
            }
        }
    }

    if (barrier) {
        barrier->wait();
        return;
    }

    drainOnCaller();
}

bool LogQueueWorker::isWorkerThread() const {
    std::lock_guard<std::mutex> lock(lifecycle_mutex_);
    return worker_active_ && worker_thread_id_ == std::this_thread::get_id();
}

void LogQueueWorker::run() {
    struct ScopeExit {
        LogQueueWorker* self;
        ~ScopeExit() {
            {
                std::lock_guard<std::mutex> lock(self->lifecycle_mutex_);
                self->worker_active_ = false;
                self->worker_thread_id_ = std::thread::id{};
            }
            self->stop_cv_.notify_all();
        }
    } on_exit{this};

    while (running_.load(std::memory_order_acquire)) {
        // Drain multiple tasks at once to reduce lock contention
        auto batch = queue_.drain(kBatchSize);

        // Execute all tasks in the batch
        for (auto& log_task : batch) {
            if (log_task) {
                log_task();
            }
        }
    }

    // Drain any tasks (including flush barriers) enqueued before stop() took effect.
    drainOnCaller();
}

void LogQueueWorker::drainOnCaller() {
    while (true) {
        auto batch = queue_.tryDrain(kBatchSize);
        if (batch.empty()) {
            break;
        }
        for (auto& log_task : batch) {
            if (log_task) {
                log_task();
            }
        }
    }
}

}  // namespace log
}  // namespace vne
