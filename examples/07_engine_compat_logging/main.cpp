/* ---------------------------------------------------------------------
 * Copyright (c) 2026 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   November 2026
 *
 * Example: Engine-style logging (vnerhi / vnegfx compatible)
 *
 * Mirrors how VertexNova engine samples initialise logging today:
 *   - LoggerConfig with eConsole
 *   - configureLogger once
 *   - CREATE_VNE_LOGGER_CATEGORY + VNE_LOG_*
 *   - Logging::shutdown() on exit
 *
 * Existing ../vnerhi and ../vnegfx call sites keep working with no changes.
 * New helpers (setAppLogDirectory, defaultLogFilePath, empty file_path
 * resolution) are optional — shown in comments only.
 * ----------------------------------------------------------------------
 */

#include <vertexnova/logging/logging.h>

namespace {
CREATE_VNE_LOGGER_CATEGORY("engine.compat.example")
}

/**
 * Same shape as vnerhi Application::initLogging / vnegfx Application ctor /
 * Qt SampleApp::configureLogging.
 */
static void configureEngineConsoleLogging() {
    vne::log::LoggerConfig config;
    config.name = vne::log::kDefaultLoggerName;
    config.sink = vne::log::LogSinkType::eConsole;
    config.console_pattern = "%x [%l] [%n] %v";
    config.flush_level = vne::log::LogLevel::eInfo;
    config.log_level = vne::log::LogLevel::eInfo;
    config.async = false;
    vne::log::Logging::configureLogger(config);
}

int main() {
    configureEngineConsoleLogging();

    VNE_LOG_INFO << "Engine-compatible console logging initialised";
    VNE_LOG_WARN << "Existing vnerhi / vnegfx configureLogger + VNE_LOG_* need no source changes";
    VNE_LOG_ERROR << "configureLogger is idempotent (build-then-publish); safe to call again";

    // Optional (not required by current engine samples):
    //
    // Mobile — after the platform gives a writable root (files_root / Documents):
    //   vne::log::Logging::setAppLogDirectory(files_root);
    //   vne::log::Logging::addFileSink(vne::log::kDefaultLoggerName,
    //                                  files_root + "/vnerhi_sample.log");
    //
    // Or platform log folder + eBoth (desktop / after setAppLogDirectory):
    //   auto cfg = vne::log::Logging::defaultLoggerConfig();
    //   cfg.sink = vne::log::LogSinkType::eBoth;
    //   cfg.file_path = vne::log::Logging::defaultLogFilePath("engine_sample.log");
    //   vne::log::Logging::configureLogger(cfg);

    vne::log::Logging::shutdown();
    return 0;
}
