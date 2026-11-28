# Changelog

## Unreleased

### Features

* Millisecond timestamps in `%x` (`YYYY-MM-DD HH:MM:SS.mmm`) for frame-level debugging
* Async logs preserve producer thread ID (`%t`) and timestamp via `LogCapture`
* Android console sink routes to logcat (`__android_log_write`)
* Disabled log levels skip argument evaluation (`VNE_LOG_DEBUG << expensive()` is free when disabled)
* `VNE_LOG_FATAL` flushes every registered logger after writing the line
* `Logging::defaultLogFilePath(filename)` builds a path under the platform/app log directory
* `configureLogger` resolves an empty `file_path` via `defaultLogFilePath("vne.log")` when a file sink is requested
* Example `07_engine_compat_logging` mirrors vnerhi/vnegfx console init (no consumer API break)
* `LogCapture` stores a numeric thread id (no per-log `std::string` copy on the async enqueue path)
* Async queue uses concrete `LogTask` messages (hot path no longer type-erases through `std::function`)

### Bug Fixes

* Emscripten / release-please Web builds use static `.a` (shared installed `.so` and failed the `.wasm`/`.a`/`.js` check)
* Windows release-please no longer pins `Visual Studio 17 2022` (`windows-latest` ships VS 2026 only)
* Async `flush()` no longer races the worker or hangs on empty-queue TOCTOU
* Async `stop()` / `shutdown()` drains all pending messages (no silent drops)
* `Logging::getLogger` returns `nullptr` before `initialize` instead of crashing
* `configureLogger` is idempotent: build-then-publish via `LogManager::replaceLogger` (no empty-logger window, no duplicate sinks)
* Log / flush levels are atomic for safe runtime changes from a UI thread
* `LoggerController` uses `shared_mutex` + O(1) `string_view` lookup; disabled levels skip `shared_ptr` copies
* `Logging` static state is mutex-guarded; `getLogManager()` returns by value
* `~LogManager` calls `finalize()` so destroyed managers do not leak workers/files into the controller
* `VNE_LOG_*` macros use a for-init form (no `-Wdangling-else` on unbraced if/else)
* `defaultLoggerConfig` no longer creates log directories when sink stays console-only

### Features

* `Logging::flush()` / `Logging::flush(name)` drain async sinks without shutting down
* `LoggerController::getLoggerIfEnabled` for allocation-free disabled-level checks

### Documentation

* README "Built for real-time 3D apps" section
* Known limitations in Troubleshooting; flush/shutdown guidance in Best Practices
* Wiki + examples README updated for examples 06/07, platform paths, `%n` = category, async flush markers
* Fixed stale `%c` pattern (not a token) in User Guide and `01_hello_logging`

## [1.3.3](https://github.com/vertexnova/vnelogging/compare/v1.3.2...v1.3.3) (2026-11-05)


### Bug Fixes

* fixing logging flush issue ([#22](https://github.com/vertexnova/vnelogging/issues/22)) ([bb790ed](https://github.com/vertexnova/vnelogging/commit/bb790ed76bace89980274574a8f138abc8a21953))

## [1.3.2](https://github.com/vertexnova/vnelogging/compare/v1.3.1...v1.3.2) (2026-05-22)


### Bug Fixes

* Enhance logging examples and configuration for cross-platform use ([#20](https://github.com/vertexnova/vnelogging/issues/20)) ([967e449](https://github.com/vertexnova/vnelogging/commit/967e4495e670d001bb48cab2dec5dba54de29e38))

## [1.3.1](https://github.com/vertexnova/vnelogging/compare/v1.3.0...v1.3.1) (2026-05-17)


### Bug Fixes

* Fixed the console logs flushing logic. ([#18](https://github.com/vertexnova/vnelogging/issues/18)) ([9e20c66](https://github.com/vertexnova/vnelogging/commit/9e20c66b9f7ccdd7bf0ce59981b545da7fa84943))

## [1.3.0](https://github.com/vertexnova/vnelogging/compare/v1.2.2...v1.3.0) (2026-05-03)


### Features

* enhance CMake configuration for vnelogging installation and vnecommon integration ([#16](https://github.com/vertexnova/vnelogging/issues/16)) ([75a96ec](https://github.com/vertexnova/vnelogging/commit/75a96ecf9dea805a6130b69c0492221ec8eac333))

## [1.2.2](https://github.com/vertexnova/vnelogging/compare/v1.2.1...v1.2.2) (2026-05-03)


### Bug Fixes

* added validation step and documentation to find the relase issue ([#14](https://github.com/vertexnova/vnelogging/issues/14)) ([f9645bb](https://github.com/vertexnova/vnelogging/commit/f9645bb65216c2cce6520baff19c838fb430605e))

## [1.2.1](https://github.com/vertexnova/vnelogging/compare/v1.2.0...v1.2.1) (2026-05-03)


### Bug Fixes

* Enhance CMake installation for iOS and improve header organization ([#12](https://github.com/vertexnova/vnelogging/issues/12)) ([0914ac3](https://github.com/vertexnova/vnelogging/commit/0914ac3c72ca5b5820d8457fdf72f09b5e8d6d4f))

## [1.2.0](https://github.com/vertexnova/vnelogging/compare/v1.1.0...v1.2.0) (2026-05-03)


### Features

* enhance CMake installation to include vnecommon headers ([#10](https://github.com/vertexnova/vnelogging/issues/10)) ([28cd336](https://github.com/vertexnova/vnelogging/commit/28cd336cda986a610fcbe057ac1e82e6b5669d25))

## [1.1.0](https://github.com/vertexnova/vnelogging/compare/v1.0.0...v1.1.0) (2026-05-02)


### Features

* CI and lib change to build with static and shared libs. ([#8](https://github.com/vertexnova/vnelogging/issues/8)) ([6fb64ef](https://github.com/vertexnova/vnelogging/commit/6fb64ef70a3ff0609b2d6ea1681ae48ed6625f3a))


### Bug Fixes

* update platform-specific library linking comments and iOS framew… ([#7](https://github.com/vertexnova/vnelogging/issues/7)) ([3ee240c](https://github.com/vertexnova/vnelogging/commit/3ee240c095abc3d9d065a5665a116dec7d90c434))

## 1.0.0 (2026-05-02)

* Initial version tracking for release artifacts and CI.
