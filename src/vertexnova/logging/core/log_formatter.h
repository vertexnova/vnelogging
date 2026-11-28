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

#include "log_level.h"
#include "time_stamp.h"

#include <chrono>
#include <cstdint>
#include <string>

namespace vne::log {

/**
 * @struct LogCapture
 * @brief Snapshot of time and thread identity taken when a log line is produced.
 *
 * Purpose: when logging is asynchronous, the worker thread formats and writes
 * the line later. If `%x` (timestamp) and `%t` (thread ID) were computed then,
 * every async line would show the worker's clock and thread — wrong for
 * real-time / multi-threaded apps (e.g. a render thread logging "frame N").
 *
 * AsyncLogger fills a LogCapture on the producing thread before queueing the
 * message. The worker installs it with ScopedLogCapture so LogFormatter::format
 * uses these values. Sync logging leaves no capture installed; the formatter
 * then uses the current time and thread as before.
 *
 * thread_id is a stable numeric id (not a string) so enqueue stays allocation-free.
 * `%t` formats it as "Thread-N" only when the pattern asks for it.
 */
struct LogCapture {
    std::chrono::system_clock::time_point time_point{};  //!< Wall clock when the log was produced.
    std::uint32_t thread_id = 0;  //!< Producer thread id (0 = unset → use formatting thread).
    TimeStampType time_stamp_type = TimeStampType::eLocal;  //!< Local vs UTC for `%x`.
};

/**
 * @class ScopedLogCapture
 * @brief RAII guard that installs a LogCapture for the current thread.
 *
 * While the guard is alive, LogFormatter::format reads `%x` / `%t` from the
 * installed capture. Destroying the guard restores any previous capture
 * (supports nesting). AsyncLogger's worker creates one guard per queued task
 * before calling sinks.
 */
class VNE_LOGGING_API ScopedLogCapture {
   public:
    explicit ScopedLogCapture(LogCapture capture);
    ~ScopedLogCapture();

    ScopedLogCapture(const ScopedLogCapture&) = delete;
    ScopedLogCapture& operator=(const ScopedLogCapture&) = delete;

   private:
    LogCapture capture_;
    LogCapture* previous_;
};

/**
 * @class LogFormatter
 * @brief A class for formatting log messages.
 */
class VNE_LOGGING_API LogFormatter {
   public:
    /**
     * @brief Formats a log message according to the specified format.
     *
     * When a ScopedLogCapture is active on this thread, `%x` and `%t` use the
     * captured time and thread ID. Otherwise they use the current clock and
     * the formatting thread's ID.
     *
     * @param name The category name for the log message.
     * @param level The log level.
     * @param time_stamp_type The type of timestamp to generate. This specifies whether the timestamp should be in local
     * time or UTC. Ignored for `%x` when a LogCapture is installed (the capture's type is used).
     * @param message The log message.
     * @param file The name of the source file where the log was generated.
     * @param function The function from which the log is called.
     * @param line The line number in the source file where the log was generated.
     * @param format The format string for the log message. Defaults to "%x [%l] [%n] :: %v : [%!], [%#]".
     * @return The formatted log message.
     */
    static std::string format(const std::string& name,
                              LogLevel level,
                              TimeStampType time_stamp_type,
                              const std::string& message,
                              const std::string& file,
                              const std::string& function,
                              uint32_t line,
                              const std::string& format = "%x [%l] [%n] :: %v : [%!], [%#]");

    /**
     * @brief Returns a stable numeric ID for the calling thread (assigned once).
     */
    static std::uint32_t getThreadIdNumber();

    /**
     * @brief Returns a stable string ID for the calling thread (e.g. "Thread-1").
     * @return Reference to a thread_local cached label.
     */
    static const std::string& getThreadID();

    /**
     * @brief Formats a numeric thread id as "Thread-N".
     */
    static std::string formatThreadId(std::uint32_t id);

   private:
    friend class ScopedLogCapture;

    static LogCapture*& currentCapture();
};

}  // namespace vne::log
