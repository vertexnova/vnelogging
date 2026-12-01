# API Reference

## Main types

| Type | Purpose |
|------|---------|
| `Logging` | Static setup: `configureLogger`, `initialize`, `shutdown`, `flush`, `getLogger` |
| `LoggerConfig` | Configuration struct |
| `ILogger` | Programmatic API: `log()`, `flush()`, `addLogSink()` |
| `LogLevel` | eTrace, eDebug, eInfo, eWarn, eError, eFatal |
| `LogSinkType` | eNone, eConsole, eFile, eBoth |

## Macros

| Macro | Description |
|-------|-------------|
| `CREATE_VNE_LOGGER_CATEGORY("name")` | Define category (once per file) |
| `VNE_LOG_TRACE` … `VNE_LOG_FATAL` | Log with default logger |
| `VNE_LOG_*_L("logger")` | Log with named logger |
| `VNE_LOG_*_LC("logger", "cat")` | Log with named logger and category |

Macros are **statements** (for-init early-out). Disabled levels do not evaluate streamed arguments. Do not use them as expressions.

`VNE_LOG_FATAL` writes the line, then flushes every registered logger.

## Pattern tokens

| Token | Meaning |
|-------|---------|
| `%x` | Timestamp with milliseconds (`YYYY-MM-DD HH:MM:SS.mmm`) |
| `%l` | Log level |
| `%n` | Category name |
| `%t` | Thread ID (formatting thread) |
| `%v` | Message |
| `%!` | Function name |
| `%$` | File path |
| `%#` | Line number |

## Key methods

**Logging (static):**
- `configureLogger(config)` — Build fully then publish atomically (safe to call again). If sink is `eFile`/`eBoth` and `file_path` is empty, uses `defaultLogFilePath("vne.log")`. On Web, configured file sinks are unavailable (`eFile`/`eBoth` skip file sink creation).
- `defaultLoggerConfig()` — Console defaults; sets `file_path` hint when a platform dir exists (does not create dirs).
- `initialize(name, async)` — Alternative setup
- `shutdown()` — Drain async queues, flush, and close (call before exit / DLL unload)
- `flush()` / `flush(name)` — Drain async sinks without shutting down
- `getLogManager()` — Shared pointer by value (null before init / after shutdown)
- `getLogger(name)` — Logger instance, or `nullptr` if missing
- `setLogLevel(name, level)` / `setFlushLevel(name, level)` — Atomic runtime changes
- `addConsoleSink(name)` / `addFileSink(name, path, append = true)` — Add sinks
- `setConsolePattern` / `setFilePattern` — Format patterns (set before concurrent logging)
- `getLogDirectory()` / `getPlatformSpecificLogDirectory()` — Platform or app log dir (`""` on Android/visionOS/Web until set)
- `setAppLogDirectory(path)` — Needed on iOS / visionOS / Android only when using the default file path and no platform path is available; an explicit `LoggerConfig::file_path` does not require this. Empty resets.
- `defaultLogFilePath(filename = "vne.log")` — Join platform/app log dir with a filename
- `ensureLogDirectoryExists(path)` / `createLoggingFolder(base, file)` — Directory helpers

**ILogger:**
- `log()`, `flush()`, `addLogSink()`, `setCurrentLogLevel()`, `setFlushLevel()`, `getName()`, `clone()`

**Colors:**
- `vne::log::setColorEnabled(bool)` / `isColorEnabled()` — runtime override; also respects `NO_COLOR`

---

For full Doxygen API docs, build with:
```bash
cmake -DENABLE_DOXYGEN=ON -B build
cmake --build build --target doc_doxygen
```

Or: `./scripts/tools/generate-docs.sh --api-only`
