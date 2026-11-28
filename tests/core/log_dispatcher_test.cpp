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

#include <gtest/gtest.h>

#include "vertexnova/logging/core/log_dispatcher.h"
#include "vertexnova/logging/core/log_sink.h"
#include "vertexnova/logging/core/log_formatter.h"
#include "mocks/log_sink_mock.h"

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <thread>

using namespace vne;
class LogDispatcherTest : public ::testing::Test {
   protected:
    void SetUp() override {
        // Create some mock log sinks
        log_sink1_ = std::make_unique<log::LogSinkMock>();
        log_sink2_ = std::make_unique<log::LogSinkMock>();
        log_sinks_.push_back(std::move(log_sink1_));
        log_sinks_.push_back(std::move(log_sink2_));
    }

    void TearDown() override { log_sinks_.clear(); }

   protected:
    std::vector<std::unique_ptr<log::ILogSink>> log_sinks_;
    std::unique_ptr<log::LogSinkMock> log_sink1_;
    std::unique_ptr<log::LogSinkMock> log_sink2_;
};

TEST_F(LogDispatcherTest, TestDispatchAndFlush) {
    log::LogDispatcher dispatcher;

    // Set expectations for log method calls
    EXPECT_CALL(*dynamic_cast<log::LogSinkMock*>(log_sinks_[0].get()),
                log("Test Logger",
                    log::LogLevel::eInfo,
                    log::TimeStampType::eLocal,
                    "Test message",
                    "TestFile",
                    "TestFunction",
                    123));
    EXPECT_CALL(*dynamic_cast<log::LogSinkMock*>(log_sinks_[1].get()),
                log("Test Logger",
                    log::LogLevel::eInfo,
                    log::TimeStampType::eLocal,
                    "Test message",
                    "TestFile",
                    "TestFunction",
                    123));

    // Dispatch a log message
    dispatcher.dispatch(log_sinks_,
                        "Test Logger",
                        log::LogLevel::eInfo,
                        log::TimeStampType::eLocal,
                        "Test message",
                        "TestFile",
                        "TestFunction",
                        123);

    // Flush log sinks
    EXPECT_CALL(*dynamic_cast<log::LogSinkMock*>(log_sinks_[0].get()), flush(log::LogLevel::eInfo));
    EXPECT_CALL(*dynamic_cast<log::LogSinkMock*>(log_sinks_[1].get()), flush(log::LogLevel::eInfo));
    dispatcher.flush(log_sinks_, log::LogLevel::eInfo);
}

TEST_F(LogDispatcherTest, FlushWaitsForInFlightLogBeforeFlushingSink) {
    class BlockingLogSink final : public log::ILogSink {
       public:
        BlockingLogSink(std::promise<void>& log_started, std::shared_future<void> allow_finish)
            : log_started_(log_started)
            , allow_finish_(std::move(allow_finish)) {}

        void log(const std::string& /*name*/,
                 log::LogLevel /*level*/,
                 log::TimeStampType /*time_stamp_type*/,
                 const std::string& /*message*/,
                 const std::string& /*file*/,
                 const std::string& /*function*/,
                 uint32_t /*line*/) override {
            log_started_.set_value();
            allow_finish_.wait();
            log_finished.store(true, std::memory_order_release);
        }

        void flush() override {
            saw_log_finished_in_flush.store(log_finished.load(std::memory_order_acquire), std::memory_order_release);
            flush_called.store(true, std::memory_order_release);
        }

        void flush(log::LogLevel /*level*/) override { flush(); }

        [[nodiscard]] std::string getPattern() const override { return ""; }

        void setPattern(const std::string& /*pattern*/) override {}

        [[nodiscard]] std::unique_ptr<log::ILogSink> clone() const override { return nullptr; }

        std::atomic<bool> log_finished{false};
        std::atomic<bool> flush_called{false};
        std::atomic<bool> saw_log_finished_in_flush{false};

       private:
        std::promise<void>& log_started_;
        std::shared_future<void> allow_finish_;
    };

    std::promise<void> log_started;
    std::promise<void> allow_finish;
    auto sink = std::make_unique<BlockingLogSink>(log_started, allow_finish.get_future().share());
    auto* sink_ptr = sink.get();

    std::vector<std::unique_ptr<log::ILogSink>> sinks;
    sinks.push_back(std::move(sink));

    log::LogDispatcher dispatcher;
    dispatcher.dispatch(sinks,
                        "Test Logger",
                        log::LogLevel::eFatal,
                        log::TimeStampType::eLocal,
                        "Fatal message",
                        "TestFile",
                        "TestFunction",
                        42);

    // Wait until the worker has popped the task and entered sink->log().
    log_started.get_future().wait();

    std::atomic<bool> flush_returned{false};
    std::thread flusher([&]() {
        dispatcher.flush(sinks, log::LogLevel::eFatal);
        EXPECT_TRUE(sink_ptr->log_finished.load(std::memory_order_acquire));
        EXPECT_TRUE(sink_ptr->flush_called.load(std::memory_order_acquire));
        flush_returned.store(true, std::memory_order_release);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(flush_returned.load(std::memory_order_acquire));
    EXPECT_FALSE(sink_ptr->flush_called.load(std::memory_order_acquire));

    allow_finish.set_value();
    flusher.join();

    EXPECT_TRUE(flush_returned.load(std::memory_order_acquire));
    EXPECT_TRUE(sink_ptr->saw_log_finished_in_flush.load(std::memory_order_acquire));
}
