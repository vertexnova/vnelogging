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

#include "log_queue.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

/**
 * @file log_queue_worker.h
 *
 * @brief Worker that processes log tasks from a queue.
 *
 * The LogQueueWorker class is responsible for managing a worker thread
 * that continuously processes log tasks from a LogQueue instance.
 */

namespace vne::log {

/**
 * @brief Log queue worker class.
 *
 * Manages a worker thread that processes log tasks from a queue.
 */
class VNE_LOGGING_API LogQueueWorker {
   public:
    /**
     * @brief Constructs a LogQueueWorker instance.
     *
     * @param queue Reference to a LogQueue instance.
     */
    explicit LogQueueWorker(LogQueue& queue);

    /**
     * @brief Destructor.
     *
     * Ensures the worker thread is stopped before destruction.
     */
    ~LogQueueWorker();

    /**
     * @brief Starts the log queue worker thread.
     *
     * This method launches a worker thread that continuously
     * processes log tasks from the queue.
     */
    void start();

    /**
     * @brief Stops the log queue worker thread.
     *
     * This method stops the worker thread and waits for it to
     * finish processing any remaining tasks.
     */
    void stop();

    /**
     * @brief Flushes all pending log tasks.
     *
     * Waits until every task enqueued before this call has finished executing,
     * including tasks already removed from the queue and in flight on the worker
     * thread. When the worker is not running, drains remaining tasks on the caller.
     */
    void flush();

    /**
     * @brief Checks whether the calling thread is this worker's thread.
     *
     * @return True if invoked on the active worker thread, false otherwise.
     */
    [[nodiscard]] bool isWorkerThread() const;

   private:
    /**
     * @brief Worker thread function.
     *
     * Continuously processes log tasks from the queue while the
     * worker is running.
     */
    void run();

    /**
     * @brief Drains and executes all remaining tasks in the queue on the calling thread.
     */
    void drainOnCaller();

    // Deleted copy constructor
    LogQueueWorker(const LogQueueWorker&) = delete;

    // Deleted copy assignment operator
    LogQueueWorker& operator=(const LogQueueWorker&) = delete;

   private:
    LogQueue& queue_;                     //!< Reference to the log queue.
    std::atomic<bool> running_;           //!< Flag indicating whether the worker loop should keep running.
    std::thread worker_thread_;           //!< Worker thread.
    mutable std::mutex lifecycle_mutex_;  //!< Guards start/stop/flush lifecycle transitions.
    std::condition_variable stop_cv_;     //!< Notified when the worker thread finishes exiting.
    bool worker_active_ = false;          //!< True while the worker thread is executing run().
    std::thread::id worker_thread_id_{};  //!< ID of the active worker thread.
};

}  // namespace vne::log
