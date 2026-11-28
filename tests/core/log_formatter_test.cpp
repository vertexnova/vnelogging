/* ---------------------------------------------------------------------
 * Copyright (c) 2024 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   JULY-2024
 *
 * Autodoc:   yes
 * ----------------------------------------------------------------------
 */

#include "vertexnova/logging/core/log_formatter.h"
#include "vertexnova/logging/core/log_level.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <ctime>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <regex>

class LogFormatterTest : public ::testing::Test {};

TEST_F(LogFormatterTest, FormatTimestamp) {
    std::string format = "%x";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    // YYYY-MM-DD HH:MM:SS.mmm
    EXPECT_TRUE(std::regex_match(formatted, std::regex(R"(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\.\d{3})")))
        << "formatted='" << formatted << "'";
}

TEST_F(LogFormatterTest, FormatTimestampUsesLogCapture) {
    using namespace std::chrono;
    vne::log::LogCapture capture;
    capture.time_point = system_clock::from_time_t(1592229296) + milliseconds(123);
    capture.thread_id = 42;
    capture.time_stamp_type = vne::log::TimeStampType::eUtc;

    vne::log::ScopedLogCapture guard(capture);
    std::string formatted = vne::log::LogFormatter::format(
        "cat", vne::log::LogLevel::eInfo, vne::log::TimeStampType::eUtc, "msg", "f", "fn", 1, "%x %t");
    EXPECT_TRUE(formatted.ends_with(" Thread-42"));
    EXPECT_NE(formatted.find(".123 "), std::string::npos);
}

TEST_F(LogFormatterTest, FormatLoggerName) {
    std::string format = "%n";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, logger_name);
}

TEST_F(LogFormatterTest, FormatLogLevel) {
    std::string format = "%l";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, "INFO");
}

TEST_F(LogFormatterTest, FormatFunction) {
    std::string format = "%!";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, function);
}

TEST_F(LogFormatterTest, FormatFile) {
    std::string format = "%$";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, file);
}

TEST_F(LogFormatterTest, FormatLine) {
    std::string format = "%#";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, std::to_string(line));
}

TEST_F(LogFormatterTest, FormatMessage) {
    std::string format = "%v";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, message);
}

TEST_F(LogFormatterTest, FormatThreadID) {
    std::string format = "%t";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_NE(formatted.find("Thread-"), std::string::npos);
}

TEST_F(LogFormatterTest, FormatComplex) {
    std::string format = "%x [%l] [%n] [%$] [%!] %v:%#";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_TRUE(std::regex_match(
        formatted,
        std::regex(
            R"(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\.\d{3} \[INFO\] \[TestLogger\] \[TestFile\] \[TestFunction\] Test message:42)")))
        << "formatted='" << formatted << "'";
}

TEST_F(LogFormatterTest, FormatUnknown) {
    std::string format = "%unknown";
    std::string logger_name = "TestLogger";
    std::string message = "Test message";
    std::string file = "TestFile";
    std::string function = "TestFunction";
    uint32_t line = 42;
    auto log_level = vne::log::LogLevel::eInfo;
    auto time_stamp_type = vne::log::TimeStampType::eLocal;

    std::string formatted =
        vne::log::LogFormatter::format(logger_name, log_level, time_stamp_type, message, file, function, line, format);
    EXPECT_EQ(formatted, format);
}
