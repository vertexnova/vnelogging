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

#include "console_log_sink.h"
#include "log_formatter.h"
#include "text_color.h"

#include <iostream>
#include <memory>
#include <sstream>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

namespace vne {  // Outer namespace
namespace log {  // Inner namespace

ConsoleLogSink::ConsoleLogSink()
    : pattern_("%x [%l] %v") {}

ConsoleLogSink::~ConsoleLogSink() {}

void ConsoleLogSink::log(const std::string& name,
                         LogLevel level,
                         TimeStampType time_stamp_type,
                         const std::string& message,
                         const std::string& file,
                         const std::string& function,
                         uint32_t line) {
    std::string formatted_log =
        LogFormatter::format(name, level, time_stamp_type, message, file, function, line, pattern_);

#if defined(__ANDROID__)
    // stdout/stderr are discarded on Android; route to logcat instead.
    android_LogPriority priority = ANDROID_LOG_INFO;
    switch (level) {
        case LogLevel::eTrace:
            priority = ANDROID_LOG_VERBOSE;
            break;
        case LogLevel::eDebug:
            priority = ANDROID_LOG_DEBUG;
            break;
        case LogLevel::eInfo:
            priority = ANDROID_LOG_INFO;
            break;
        case LogLevel::eWarn:
            priority = ANDROID_LOG_WARN;
            break;
        case LogLevel::eError:
            priority = ANDROID_LOG_ERROR;
            break;
        case LogLevel::eFatal:
            priority = ANDROID_LOG_FATAL;
            break;
        default:
            priority = ANDROID_LOG_INFO;
            break;
    }
    const char* tag = name.empty() ? "vnelogging" : name.c_str();
    __android_log_write(priority, tag, formatted_log.c_str());
#else
    // Define colors for each log level
    TextColor color;
    switch (level) {
        case LogLevel::eTrace:
            color = TextColor(DisplayAttributes::eNormal, FGColorCode::eLightGray, BGColorCode::eDefault);
            break;
        case LogLevel::eDebug:
            color = TextColor(DisplayAttributes::eNormal, FGColorCode::eBlue, BGColorCode::eDefault);
            break;
        case LogLevel::eInfo:
            color = TextColor(DisplayAttributes::eNormal, FGColorCode::eGreen, BGColorCode::eDefault);
            break;
        case LogLevel::eWarn:
            color = TextColor(DisplayAttributes::eBold, FGColorCode::eYellow, BGColorCode::eDefault);
            break;
        case LogLevel::eError:
            color = TextColor(DisplayAttributes::eBold, FGColorCode::eRed, BGColorCode::eDefault);
            break;
        case LogLevel::eFatal:
            color = TextColor(DisplayAttributes::eBold, FGColorCode::eMagenta, BGColorCode::eDefault);
            break;
        default:
            color = TextColor(DisplayAttributes::eNormal, FGColorCode::eDefault, BGColorCode::eDefault);
            break;
    }

    std::ostringstream oss;
    oss << color << formatted_log << getResetSequence() << '\n';

    const std::string output = oss.str();
    // Errors and fatals go to stderr; everything else goes to stdout.
    // Flushing is handled separately via ConsoleLogSink::flush().
    if (level >= LogLevel::eError) {
        std::cerr << output;
    } else {
        std::cout << output;
    }
#endif
}

void ConsoleLogSink::flush() {
#if !defined(__ANDROID__)
    std::cout.flush();
    std::cerr.flush();
#endif
}

void ConsoleLogSink::flush(LogLevel level) {
#if defined(__ANDROID__)
    (void)level;
#else
    if (level >= LogLevel::eError) {
        // Error-triggered flush must drain stdout too — prior info/warn lines may still
        // be buffered on cout when the error is written to cerr (e.g. before crash).
        std::cout.flush();
        std::cerr.flush();
    } else {
        std::cout.flush();
    }
#endif
}

std::string ConsoleLogSink::getPattern() const {
    return pattern_;
}

void ConsoleLogSink::setPattern(const std::string& pattern) {
    pattern_ = pattern;
}

std::unique_ptr<ILogSink> ConsoleLogSink::clone() const {
    return std::make_unique<ConsoleLogSink>();
}

}  // namespace log
}  // namespace vne
