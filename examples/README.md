# VNE Logging Examples

Examples for the VertexNova logging library.

## Building

From the repo root:

```bash
cmake -B build -DBUILD_EXAMPLES=ON
cmake --build build
```

Or with the local-dev flag (examples + tests):

```bash
cmake -B build -DVNE_LOGGING_DEV=ON
cmake --build build
```

Binaries land in `build/bin/`.

## Available Examples

### 01_hello_logging — Getting Started

Basic setup with console + file sinks, all log levels, and stream-style logging.

**Run:** `./build/bin/01_HelloLogging`

### 02_subsystem_logging — Game Engine Style

Separate loggers for app / physics / render (levels, sinks, async).

**Run:** `./build/bin/02_SubsystemLogging`

### 03_spdlog_integration — Dual Logging Systems

Library using vne::logging next to an app that uses spdlog.

**Run:** `./build/bin/03_SpdlogIntegration`

### 04_benchmark — Performance Testing

Sync vs async latency and throughput.

**Run:** `./build/bin/04_Benchmark`

### 05_multithreaded — Concurrent Logging

Several threads logging at once; thread IDs via `%t` (async uses `LogCapture`).

**Run:** `./build/bin/05_Multithreaded`

### 06_platform_logging — Platform Log Directory

`getPlatformSpecificLogDirectory`, `setAppLogDirectory`, and `defaultLogFilePath`.
Desktop binary; mobile/web bridging snippets are in the source comments.

**Run:** `./build/bin/06_PlatformLogging`

### 07_engine_compat_logging — vnerhi / vnegfx Compatible Init

Same console-only `configureLogger` pattern as engine samples. Existing
`../vnerhi` and `../vnegfx` call sites need **no source changes**.

**Run:** `./build/bin/07_EngineCompatLogging`

## Quick Reference

| Example | Focus | Key Concepts |
|---------|-------|--------------|
| 01_hello_logging | Getting started | `LoggerConfig`, `VNE_LOG_*` |
| 02_subsystem_logging | Architecture | Multiple loggers, custom macros |
| 03_spdlog_integration | Integration | spdlog interop |
| 04_benchmark | Performance | Async vs sync |
| 05_multithreaded | Thread safety | Concurrent producers, `%t` |
| 06_platform_logging | Platform paths | `setAppLogDirectory`, `defaultLogFilePath` |
| 07_engine_compat_logging | Engine drop-in | Console `configureLogger` (vnerhi/vnegfx) |
