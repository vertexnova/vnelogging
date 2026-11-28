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
#include <thread>
#include <atomic>
#include "vertexnova/logging/core/log_queue.h"

using namespace vne;

class LogQueueTest : public ::testing::Test {
   protected:
    // Utility function to simulate a logging task that modifies a shared atomic variable
    std::function<void()> createLogTask(std::atomic<int>& counter, int id) {
        return [&counter, id]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            counter += id;
        };
    }

   protected:
    log::LogQueue log_queue_;
};

TEST_F(LogQueueTest, TestEmptyInitially) {
    ASSERT_TRUE(log_queue_.empty());
}

TEST_F(LogQueueTest, TestPushAndDrain) {
    std::atomic<int> counter(0);

    log_queue_.push(createLogTask(counter, 1));
    log_queue_.push(createLogTask(counter, 2));

    ASSERT_FALSE(log_queue_.empty());

    auto batch = log_queue_.drain();
    ASSERT_EQ(batch.size(), 2u);

    for (auto& task : batch) {
        task();
    }

    ASSERT_EQ(counter.load(), 3);
    ASSERT_TRUE(log_queue_.empty());
}

TEST_F(LogQueueTest, TestDrainBlocksWhenEmpty) {
    std::atomic<int> counter(0);
    auto log_task = createLogTask(counter, 1);

    std::thread t([&]() {
        // This will block until a task is pushed
        auto batch = log_queue_.drain();
        ASSERT_EQ(batch.size(), 1u);
        batch[0]();
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ASSERT_TRUE(log_queue_.empty());

    log_queue_.push(log_task);

    t.join();
    ASSERT_TRUE(log_queue_.empty());
    ASSERT_EQ(counter.load(), 1);
}

TEST_F(LogQueueTest, TestConcurrentPushAndDrain) {
    std::atomic<int> counter(0);
    constexpr int kProducers = 4;
    constexpr int kTasksPerProducer = 25;

    std::vector<std::thread> producers;
    producers.reserve(kProducers);
    for (int p = 0; p < kProducers; ++p) {
        producers.emplace_back([&, p]() {
            for (int i = 0; i < kTasksPerProducer; ++i) {
                log_queue_.push(createLogTask(counter, 1));
                (void)p;
            }
        });
    }

    std::atomic<int> drained(0);
    const int total = kProducers * kTasksPerProducer;
    std::thread consumer([&]() {
        while (drained.load() < total) {
            auto batch = log_queue_.drain();
            for (auto& task : batch) {
                task();
                drained.fetch_add(1);
            }
        }
    });

    for (auto& t : producers) {
        t.join();
    }
    consumer.join();

    ASSERT_EQ(counter.load(), total);
    ASSERT_TRUE(log_queue_.empty());
}
