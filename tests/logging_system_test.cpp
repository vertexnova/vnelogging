#include "gtest/gtest.h"
#include "vertexnova/logging/logging.h"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <thread>
#include <vector>

#include "stream_redirect.h"

using namespace vne;
namespace fs = std::filesystem;

namespace {
constexpr const char* kTestDir = "test_dir";

CREATE_VNE_LOGGER_CATEGORY("logging.system.test");
}  // namespace

// Define a test fixture for Logging
class LoggingSystemTest : public ::testing::Test {
   protected:
    void SetUp() override {
        cout_redirect_ = std::make_unique<StreamRedirect>(std::cout, cout_buffer_.rdbuf());
        cerr_redirect_ = std::make_unique<StreamRedirect>(std::cerr, cerr_buffer_.rdbuf());
    }

    void TearDown() override {
        // Reset redirects first so exception messages reach the console.
        cout_redirect_.reset();
        cerr_redirect_.reset();

        try {
            std::filesystem::remove_all(kTestDir);
        } catch (const std::exception& e) {
            std::cerr << "Exception during TearDown(): " << e.what() << std::endl;
        }
    }

    void clearCapturedOutput() {
        cout_buffer_.str("");
        cout_buffer_.clear();
        cerr_buffer_.str("");
        cerr_buffer_.clear();
    }

    std::string capturedConsoleOutput() const { return cout_buffer_.str() + cerr_buffer_.str(); }

   protected:
    std::stringstream cout_buffer_;
    std::stringstream cerr_buffer_;
    std::unique_ptr<StreamRedirect> cout_redirect_;
    std::unique_ptr<StreamRedirect> cerr_redirect_;
};

TEST_F(LoggingSystemTest, StartUpAndShutDown) {
    ASSERT_NO_THROW(log::Logging::initialize("test_logger"));
    log::Logging::shutdown();
}

TEST_F(LoggingSystemTest, GetLoggerBeforeInitializeReturnsNull) {
    log::Logging::shutdown();  // ensure clean state
    EXPECT_EQ(log::Logging::getLogger("anything"), nullptr);
}

TEST_F(LoggingSystemTest, DisabledLevelDoesNotEvaluateArguments) {
    log::LoggerConfig cfg = log::Logging::defaultLoggerConfig();
    cfg.name = log::kDefaultLoggerName;
    cfg.sink = log::LogSinkType::eConsole;
    cfg.log_level = log::LogLevel::eWarn;
    cfg.async = false;
    log::Logging::configureLogger(cfg);

    std::atomic<int> side_effect{0};
    auto bump = [&]() {
        side_effect.fetch_add(1);
        return "should-not-appear";
    };

    VNE_LOG_DEBUG << bump();
    VNE_LOG_INFO << bump();
    EXPECT_EQ(side_effect.load(), 0);

    VNE_LOG_WARN << bump();
    EXPECT_EQ(side_effect.load(), 1);

    log::Logging::shutdown();
}

TEST_F(LoggingSystemTest, ConfigureLoggerTwiceIsIdempotent) {
    const std::string msg = "once-only";
    log::LoggerConfig cfg;
    cfg.name = log::kDefaultLoggerName;
    cfg.sink = log::LogSinkType::eConsole;
    cfg.console_pattern = "%v";
    cfg.log_level = log::LogLevel::eInfo;
    cfg.async = false;

    log::Logging::configureLogger(cfg);
    log::Logging::configureLogger(cfg);  // must not duplicate sinks

    clearCapturedOutput();
    VNE_LOG_INFO << msg;

    const std::string output = capturedConsoleOutput();
    const auto first = output.find(msg);
    ASSERT_NE(first, std::string::npos);
    EXPECT_EQ(output.find(msg, first + msg.size()), std::string::npos);

    log::Logging::shutdown();
}

TEST_F(LoggingSystemTest, FlushWithoutShutdown) {
#ifndef VNE_PLATFORM_WEB
    fs::create_directories(kTestDir);
    const std::string path = std::string(kTestDir) + "/flush_api.log";

    log::LoggerConfig cfg;
    cfg.name = log::kDefaultLoggerName;
    cfg.sink = log::LogSinkType::eFile;
    cfg.file_path = path;
    cfg.file_pattern = "%v";
    cfg.file_append = false;
    cfg.log_level = log::LogLevel::eTrace;
    cfg.flush_level = log::LogLevel::eFatal;
    cfg.async = false;
    log::Logging::configureLogger(cfg);

    VNE_LOG_INFO << "flush-api-line";
    log::Logging::flush();

    std::ifstream in(path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    EXPECT_NE(buffer.str().find("flush-api-line"), std::string::npos);

    log::Logging::flush(log::kDefaultLoggerName);
    log::Logging::shutdown();
#endif
}

TEST_F(LoggingSystemTest, UnbracedIfElseCompiles) {
    log::LoggerConfig cfg = log::Logging::defaultLoggerConfig();
    cfg.name = log::kDefaultLoggerName;
    cfg.sink = log::LogSinkType::eConsole;
    cfg.log_level = log::LogLevel::eInfo;
    cfg.async = false;
    log::Logging::configureLogger(cfg);

    const bool cond = true;
    // Must not trigger -Wdangling-else with the for-init macro form.
    if (cond)
        VNE_LOG_INFO << "then-branch";
    else
        VNE_LOG_INFO << "else-branch";

    if (!cond)
        VNE_LOG_WARN << "should-skip";
    else
        VNE_LOG_INFO << "else-taken";

    log::Logging::shutdown();
}

TEST_F(LoggingSystemTest, ConcurrentConfigureWhileLogging) {
#ifndef VNE_PLATFORM_WEB
    fs::create_directories(kTestDir);
    const std::string path_a = std::string(kTestDir) + "/concurrent_a.log";
    const std::string path_b = std::string(kTestDir) + "/concurrent_b.log";

    auto make_cfg = [](const std::string& path) {
        log::LoggerConfig cfg;
        cfg.name = log::kDefaultLoggerName;
        cfg.sink = log::LogSinkType::eFile;
        cfg.file_path = path;
        cfg.file_pattern = "%v";
        cfg.file_append = false;
        cfg.log_level = log::LogLevel::eTrace;
        cfg.flush_level = log::LogLevel::eFatal;
        cfg.async = true;
        return cfg;
    };

    log::Logging::configureLogger(make_cfg(path_a));

    std::atomic<bool> run{true};
    std::atomic<int> logged{0};
    std::thread producer([&]() {
        while (run.load(std::memory_order_acquire)) {
            VNE_LOG_INFO << "msg-" << logged.fetch_add(1, std::memory_order_acq_rel);
            std::this_thread::yield();
        }
    });

    // Wait until the producer has logged at least once before reconfiguring.
    while (logged.load(std::memory_order_acquire) < 1) {
        std::this_thread::yield();
    }

    constexpr int kRounds = 20;
    for (int round = 0; round < kRounds; ++round) {
        const int before = logged.load(std::memory_order_acquire);
        log::Logging::configureLogger(make_cfg((round % 2 == 0) ? path_a : path_b));
        // Require at least one producer log after this replacement so the test
        // cannot pass without exercising overlap with concurrent logging.
        while (logged.load(std::memory_order_acquire) <= before) {
            std::this_thread::yield();
        }
    }

    run.store(false, std::memory_order_release);
    producer.join();
    EXPECT_GE(logged.load(std::memory_order_acquire), kRounds + 1);
    log::Logging::flush();
    log::Logging::shutdown();
#endif
}

TEST_F(LoggingSystemTest, GetLogManagerByValue) {
    EXPECT_EQ(log::Logging::getLogManager(), nullptr);
    log::Logging::initialize(log::kDefaultLoggerName);
    auto manager = log::Logging::getLogManager();
    ASSERT_NE(manager, nullptr);
    EXPECT_NE(manager->getLogger(log::kDefaultLoggerName), nullptr);
    log::Logging::shutdown();
    EXPECT_EQ(log::Logging::getLogManager(), nullptr);
}

TEST_F(LoggingSystemTest, FatalFlushesFileSink) {
#ifndef VNE_PLATFORM_WEB
    fs::create_directories(kTestDir);
    const std::string path = std::string(kTestDir) + "/fatal_flush.log";

    log::LoggerConfig cfg;
    cfg.name = log::kDefaultLoggerName;
    cfg.sink = log::LogSinkType::eFile;
    cfg.file_path = path;
    cfg.file_pattern = "%v";
    cfg.file_append = false;
    cfg.log_level = log::LogLevel::eTrace;
    cfg.flush_level = log::LogLevel::eFatal;
    // Sync so FATAL + flushAll is observable without racing the async worker flush path.
    cfg.async = false;
    log::Logging::configureLogger(cfg);

    VNE_LOG_INFO << "before-fatal";
    VNE_LOG_FATAL << "fatal-line";
    // Do not call flush/shutdown — FATAL must have already flushed.

    std::ifstream in(path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string content = buffer.str();
    EXPECT_NE(content.find("before-fatal"), std::string::npos);
    EXPECT_NE(content.find("fatal-line"), std::string::npos);

    log::Logging::shutdown();
#endif
}

TEST_F(LoggingSystemTest, FatalFlushesAsyncFileSink) {
#ifndef VNE_PLATFORM_WEB
    fs::create_directories(kTestDir);
    const std::string path = std::string(kTestDir) + "/fatal_async_flush.log";

    log::LoggerConfig cfg;
    cfg.name = log::kDefaultLoggerName;
    cfg.sink = log::LogSinkType::eFile;
    cfg.file_path = path;
    cfg.file_pattern = "%v";
    cfg.file_append = false;
    cfg.log_level = log::LogLevel::eTrace;
    cfg.flush_level = log::LogLevel::eFatal;
    cfg.async = true;
    log::Logging::configureLogger(cfg);

    for (int i = 0; i < 64; ++i) {
        VNE_LOG_INFO << "async-before-fatal-" << i;
    }
    VNE_LOG_FATAL << "async-fatal-line";
    // Do not call flush/shutdown — FATAL must have already drained in-flight tasks and flushed.

    std::ifstream in(path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string content = buffer.str();
    EXPECT_NE(content.find("async-before-fatal-0"), std::string::npos);
    EXPECT_NE(content.find("async-before-fatal-63"), std::string::npos);
    EXPECT_NE(content.find("async-fatal-line"), std::string::npos);

    log::Logging::shutdown();
#endif
}

TEST_F(LoggingSystemTest, ConfigureLoggerAndLogMessage) {
    std::string test_file = "test_file.log";
    std::string msg = "Testing output";
    log::LoggerConfig cfg;
    cfg.name = log::kDefaultLoggerName;
    cfg.console_pattern = "%x [%l] %v";
    cfg.file_pattern = "%x [%l] [%!] %v";
    cfg.log_level = log::LogLevel::eInfo;
    cfg.flush_level = log::LogLevel::eInfo;
    cfg.async = false;

#ifdef VNE_PLATFORM_WEB
    // Web platform: console-only logging
    cfg.sink = log::LogSinkType::eConsole;
    cfg.file_path = "";
#else
    // Desktop platforms: both console and file logging
    cfg.sink = log::LogSinkType::eBoth;
    cfg.file_path = log::Logging::createLoggingFolder(kTestDir, test_file);
#endif

    log::Logging::configureLogger(cfg);
    VNE_LOG_INFO << msg;

    // Verify console sink setup
    std::string output = capturedConsoleOutput();
    EXPECT_NE(output.find(msg), std::string::npos);

#ifndef VNE_PLATFORM_WEB
    // Verify file sink setup (only on desktop platforms)
    std::ifstream infile(cfg.file_path);
    std::string line;
    ASSERT_TRUE(std::getline(infile, line));
    EXPECT_NE(line.find(msg), std::string::npos);
#endif
}

TEST_F(LoggingSystemTest, CreateLoggingFolder) {
#ifndef VNE_PLATFORM_WEB
    // Skip this test on web platform since file logging is not supported
    std::string base_dir = kTestDir;
    std::string filename = "test.log";
    std::string log_file_path = log::Logging::createLoggingFolder(base_dir, filename);
    EXPECT_FALSE(log_file_path.empty());
#else
    // Web platform: file logging not supported, test passes
    GTEST_SKIP() << "File logging not supported on web platform";
#endif
}

TEST_F(LoggingSystemTest, MixedSyncAndAsyncLoggers) {
    log::Logging::initialize("sync.logger", false);

    // Configure a synchronous logger
    log::LoggerConfig sync_cfg;
    sync_cfg.name = "sync.logger";
    sync_cfg.sink = log::LogSinkType::eConsole;
    sync_cfg.async = false;
    log::Logging::configureLogger(sync_cfg);

    // Configure an asynchronous logger
    log::LoggerConfig async_cfg;
    async_cfg.name = "async.logger";
    async_cfg.sink = log::LogSinkType::eConsole;
    async_cfg.async = true;
    log::Logging::configureLogger(async_cfg);

    // Verify the async state of each logger
    EXPECT_FALSE(log::Logging::isLoggerAsync("sync.logger"));
    EXPECT_TRUE(log::Logging::isLoggerAsync("async.logger"));

    // Test non-existent logger
    EXPECT_FALSE(log::Logging::isLoggerAsync("nonexistent.logger"));

    log::Logging::shutdown();
}

TEST_F(LoggingSystemTest, LoggerSpecificMacros) {
    // Create two loggers with different settings
    std::string logger1_name = "test_logger1";
    std::string logger2_name = "test_logger2";
    std::string test_file1 = "logger1.log";
    std::string test_file2 = "logger2.log";
    std::string cat1 = "category1";
    std::string cat2 = "category2";

    // Create the first logger
    log::LoggerConfig cfg1;
    cfg1.name = logger1_name;
    cfg1.console_pattern = "[L1] %v";
    cfg1.file_pattern = "[L1-FILE] %v";
    cfg1.log_level = log::LogLevel::eInfo;
    cfg1.flush_level = log::LogLevel::eError;
    cfg1.async = false;

#ifdef VNE_PLATFORM_WEB
    // Web platform: console-only logging
    cfg1.sink = log::LogSinkType::eConsole;
    cfg1.file_path = "";
#else
    // Desktop platforms: both console and file logging
    cfg1.sink = log::LogSinkType::eBoth;
    cfg1.file_path = log::Logging::createLoggingFolder(kTestDir, test_file1);
#endif

    log::Logging::configureLogger(cfg1);

    // Create the second logger
    log::LoggerConfig cfg2;
    cfg2.name = logger2_name;
    cfg2.console_pattern = "[L2] %v";
    cfg2.file_pattern = "[L2-FILE] %v";
    cfg2.log_level = log::LogLevel::eInfo;
    cfg2.flush_level = log::LogLevel::eError;
    cfg2.async = false;

#ifdef VNE_PLATFORM_WEB
    // Web platform: console-only logging
    cfg2.sink = log::LogSinkType::eConsole;
    cfg2.file_path = "";
#else
    // Desktop platforms: both console and file logging
    cfg2.sink = log::LogSinkType::eBoth;
    cfg2.file_path = log::Logging::createLoggingFolder(kTestDir, test_file2);
#endif

    log::Logging::configureLogger(cfg2);

    clearCapturedOutput();

    // Use logger-specific macros
    CREATE_VNE_LOGGER_CATEGORY("test_category");

    // Log to logger 1
    VNE_LOG_INFO_L(logger1_name.c_str()) << "Message to logger 1";

    // Log to logger 2
    VNE_LOG_INFO_L(logger2_name.c_str()) << "Message to logger 2";

    // Log with explicit category
    VNE_LOG_INFO_LC(logger1_name.c_str(), cat1) << "Message to logger 1 with category 1";
    VNE_LOG_INFO_LC(logger2_name.c_str(), cat2) << "Message to logger 2 with category 2";

    log::Logging::shutdown();  // Ensure all loggers are properly shutdown

    // Verify console output
    std::string output = capturedConsoleOutput();
    EXPECT_NE(output.find("[L1] Message to logger 1"), std::string::npos);
    EXPECT_NE(output.find("[L2] Message to logger 2"), std::string::npos);
    EXPECT_NE(output.find("[L1] Message to logger 1 with category 1"), std::string::npos);
    EXPECT_NE(output.find("[L2] Message to logger 2 with category 2"), std::string::npos);

#ifndef VNE_PLATFORM_WEB
    // Verify file output (only on desktop platforms)
    std::ifstream infile1(cfg1.file_path);
    std::string line1;
    ASSERT_TRUE(std::getline(infile1, line1));
    EXPECT_NE(line1.find("[L1-FILE] Message to logger 1"), std::string::npos);

    std::ifstream infile2(cfg2.file_path);
    std::string line2;
    ASSERT_TRUE(std::getline(infile2, line2));
    EXPECT_NE(line2.find("[L2-FILE] Message to logger 2"), std::string::npos);
#endif
}

// Test to demonstrate using two different loggers with custom macros
TEST_F(LoggingSystemTest, DefaultAndClientLoggers) {
    // Create a default logger (vnelogging)
    log::LoggerConfig default_cfg;
    default_cfg.name = log::kDefaultLoggerName;
    default_cfg.sink = log::LogSinkType::eConsole;
    default_cfg.console_pattern = "[DEFAULT] %v";
    default_cfg.log_level = log::LogLevel::eInfo;
    default_cfg.async = false;
    log::Logging::configureLogger(default_cfg);

    // Create a client logger
    const char* kClientLoggerName = "client_logger";
    log::LoggerConfig client_cfg;
    client_cfg.name = kClientLoggerName;
    client_cfg.sink = log::LogSinkType::eConsole;
    client_cfg.console_pattern = "[CLIENT] %v";
    client_cfg.log_level = log::LogLevel::eInfo;
    client_cfg.async = false;
    log::Logging::configureLogger(client_cfg);

    clearCapturedOutput();

// Define custom macros for client logger
#define CLIENT_LOG_TRACE VNE_LOG_TRACE_L(kClientLoggerName)
#define CLIENT_LOG_DEBUG VNE_LOG_DEBUG_L(kClientLoggerName)
#define CLIENT_LOG_INFO VNE_LOG_INFO_L(kClientLoggerName)
#define CLIENT_LOG_WARN VNE_LOG_WARN_L(kClientLoggerName)
#define CLIENT_LOG_ERROR VNE_LOG_ERROR_L(kClientLoggerName)
#define CLIENT_LOG_FATAL VNE_LOG_FATAL_L(kClientLoggerName)

    // Use default logger macros
    VNE_LOG_INFO << "Message using default logger";
    VNE_LOG_ERROR << "Error message using default logger";

    // Use client logger macros
    CLIENT_LOG_INFO << "Message using client logger";
    CLIENT_LOG_ERROR << "Error message using client logger";

    // Verify console output (info on stdout, errors on stderr)
    std::string output = capturedConsoleOutput();

    // Default logger messages should have [DEFAULT] prefix
    EXPECT_NE(output.find("[DEFAULT] Message using default logger"), std::string::npos);
    EXPECT_NE(output.find("[DEFAULT] Error message using default logger"), std::string::npos);

    // Client logger messages should have [CLIENT] prefix
    EXPECT_NE(output.find("[CLIENT] Message using client logger"), std::string::npos);
    EXPECT_NE(output.find("[CLIENT] Error message using client logger"), std::string::npos);

// Clean up the macros
#undef CLIENT_LOG_TRACE
#undef CLIENT_LOG_DEBUG
#undef CLIENT_LOG_INFO
#undef CLIENT_LOG_WARN
#undef CLIENT_LOG_ERROR
#undef CLIENT_LOG_FATAL
}

#ifdef VNE_PLATFORM_WEB
// Web platform specific test for console-only logging
TEST_F(LoggingSystemTest, WebPlatformConsoleOnlyLogging) {
    // Test that web platform forces console-only logging regardless of configuration
    std::string msg = "Web platform console test";

    // Try to configure with file sink - should be ignored on web
    log::LoggerConfig cfg;
    cfg.name = "web_test_logger";
    cfg.sink = log::LogSinkType::eFile;  // Try to use file sink
    cfg.file_path = "/some/file/path.log";
    cfg.console_pattern = "[WEB] %v";
    cfg.log_level = log::LogLevel::eInfo;
    cfg.async = false;

    log::Logging::configureLogger(cfg);

    // Log a message
    VNE_LOG_INFO_L("web_test_logger") << msg;

    // Verify console output (should work even though we tried to use file sink)
    std::string output = capturedConsoleOutput();
    EXPECT_NE(output.find(msg), std::string::npos);
    EXPECT_NE(output.find("[WEB]"), std::string::npos);

    // Verify that no file was created (web platform doesn't support file logging)
    EXPECT_FALSE(std::filesystem::exists(cfg.file_path));

    log::Logging::shutdown();
}

TEST_F(LoggingSystemTest, WebPlatformDefaultConfig) {
    // Test that default configuration on web platform is console-only
    log::LoggerConfig default_cfg = log::Logging::defaultLoggerConfig();

    EXPECT_EQ(default_cfg.sink, log::LogSinkType::eConsole);
    EXPECT_TRUE(default_cfg.file_path.empty());
    EXPECT_FALSE(default_cfg.async);

    // Test that the configuration works
    log::Logging::configureLogger(default_cfg);

    std::string msg = "Default web config test";
    VNE_LOG_INFO << msg;

    std::string output = capturedConsoleOutput();
    EXPECT_NE(output.find(msg), std::string::npos);

    log::Logging::shutdown();
}
#endif
