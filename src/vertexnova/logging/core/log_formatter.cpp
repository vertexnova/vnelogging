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

#include "log_formatter.h"

#include <mutex>
#include <sstream>

namespace vne {  // Outer namespace
namespace log {  // Inner namespace

namespace {

struct ThreadIdState {
    std::uint32_t id = 0;
    std::string label;
};

ThreadIdState& threadIdState() {
    thread_local ThreadIdState s_state;
    return s_state;
}

}  // namespace

LogCapture*& LogFormatter::currentCapture() {
    thread_local LogCapture* s_capture = nullptr;
    return s_capture;
}

ScopedLogCapture::ScopedLogCapture(LogCapture capture)
    : capture_(std::move(capture))
    , previous_(LogFormatter::currentCapture()) {
    // Point TLS at our stack-owned copy for the guard's lifetime.
    LogFormatter::currentCapture() = &capture_;
}

ScopedLogCapture::~ScopedLogCapture() {
    LogFormatter::currentCapture() = previous_;
}

std::uint32_t LogFormatter::getThreadIdNumber() {
    ThreadIdState& state = threadIdState();
    if (state.id != 0) {
        return state.id;
    }

    static std::mutex s_id_mutex;
    static std::uint32_t s_next_id = 1;
    std::lock_guard<std::mutex> lock(s_id_mutex);
    // TLS is per-thread; lock only serializes the global counter.
    state.id = s_next_id++;
    state.label = "Thread-" + std::to_string(state.id);
    return state.id;
}

const std::string& LogFormatter::getThreadID() {
    getThreadIdNumber();
    return threadIdState().label;
}

std::string LogFormatter::formatThreadId(std::uint32_t id) {
    if (id == 0) {
        return getThreadID();
    }
    return "Thread-" + std::to_string(id);
}

std::string LogFormatter::format(const std::string& name,
                                 LogLevel level,
                                 TimeStampType time_stamp_type,
                                 const std::string& message,
                                 const std::string& file,
                                 const std::string& function,
                                 uint32_t line,
                                 const std::string& format) {
    const LogCapture* capture = currentCapture();

    std::ostringstream message_stream;
    for (size_t i = 0; i < format.length(); ++i) {
        if (format[i] == '%' && i + 1 < format.length()) {
            switch (format[i + 1]) {
                case 'x': {  // Timestamp (with milliseconds)
                    if (capture) {
                        message_stream << TimeStamp::formatTimePoint(capture->time_point, capture->time_stamp_type);
                    } else {
                        message_stream << TimeStamp::formatTimePoint(std::chrono::system_clock::now(), time_stamp_type);
                    }
                    i++;  // Skip next character
                } break;
                case 'n':  // Log category
                    message_stream << name;
                    i++;  // Skip next character
                    break;
                case 'l':  // Log level
                    message_stream << level;
                    i++;  // Skip next character
                    break;
                case 't':  // Thread ID
                    if (capture && capture->thread_id != 0) {
                        message_stream << formatThreadId(capture->thread_id);
                    } else {
                        message_stream << getThreadID();
                    }
                    i++;  // Skip next character
                    break;
                case '$':  // file name
                    message_stream << file;
                    i++;  // Skip the next character
                    break;
                case '!':  // function name
                    message_stream << function;
                    i++;  // Skip the next character
                    break;
                case '#':  // line number
                    message_stream << line;
                    i++;  // Skip the next character
                    break;
                case 'v':
                    message_stream << message;
                    i++;  // Skip the next character
                    break;
                default:
                    message_stream << format[i];
                    break;
            }
        } else {
            message_stream << format[i];
        }
    }
    return message_stream.str();
}

}  // namespace log
}  // namespace vne
