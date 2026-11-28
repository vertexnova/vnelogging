# User Guide

## Basic Usage

### Logger category

Create a category once per file (usually in an anonymous namespace):

```cpp
namespace {
CREATE_VNE_LOGGER_CATEGORY("myapp")
}  // namespace
```

### Log macros

```cpp
VNE_LOG_TRACE << "Most detailed";
VNE_LOG_DEBUG << "Debug info";
VNE_LOG_INFO  << "Normal operation";
VNE_LOG_WARN  << "Something unusual";
VNE_LOG_ERROR << "Something failed";
VNE_LOG_FATAL << "Cannot continue";  // also flushes every registered logger
```

Disabled levels skip streamed argument evaluation (`VNE_LOG_DEBUG << expensive()` is free when DEBUG is off).

### Stream API

```cpp
VNE_LOG_INFO << "User: " << name << ", Count: " << count;
```

Named logger / category variants: `VNE_LOG_INFO_L("physics")`, `VNE_LOG_INFO_LC("physics", "sim")`.

---

## Configuration

### LoggerConfig

```cpp
vne::log::LoggerConfig config;
config.name = vne::log::kDefaultLoggerName;   // "vertexnova"
config.sink = vne::log::LogSinkType::eBoth;   // Console + File
config.file_path = "logs/app.log";            // or Logging::defaultLogFilePath("app.log")
config.log_level = vne::log::LogLevel::eDebug;
config.async = false;  // true for high-throughput / render threads
config.file_append = true;

vne::log::Logging::configureLogger(config);
```

| Field | Description |
|-------|-------------|
| `name` | Logger identifier (registry key) |
| `sink` | `eConsole`, `eFile`, or `eBoth` |
| `file_path` | Log file path; if empty and sink needs a file, uses `defaultLogFilePath("vne.log")` |
| `log_level` | Minimum level to output |
| `flush_level` | Auto-flush at this level (default: eError) |
| `async` | Non-blocking queue + worker |
| `file_append` | Append (`true`) or truncate on open |
| `console_pattern` / `file_pattern` | Format strings (see below) |

`configureLogger` builds the logger fully, then publishes it (safe to call again — no duplicate sinks).

### Engine-style console only

vnerhi / vnegfx samples use console-only config — still fully supported:

```cpp
vne::log::LoggerConfig config;
config.name = vne::log::kDefaultLoggerName;
config.sink = vne::log::LogSinkType::eConsole;
config.console_pattern = "%x [%l] [%n] %v";
config.log_level = vne::log::LogLevel::eInfo;
config.async = false;
vne::log::Logging::configureLogger(config);
```

See example `07_engine_compat_logging`.

### Flush and shutdown

```cpp
vne::log::Logging::flush();                 // drain async queues, keep running
vne::log::Logging::flush("physics");        // one logger
vne::log::Logging::shutdown();              // drain, close, unregister — call before exit / DLL unload
```

---

## Format Patterns

| Pattern | Output |
|---------|--------|
| `%x` | Timestamp with milliseconds (`YYYY-MM-DD HH:MM:SS.mmm`) |
| `%l` | Log level (`INFO`, `DEBUG`, …) |
| `%n` | **Category** (from `CREATE_VNE_LOGGER_CATEGORY` / macro category arg) |
| `%t` | Thread ID (async: producer thread via `LogCapture`) |
| `%v` | Message |
| `%$` | Source file |
| `%!` | Function name |
| `%#` | Line number |

There is no `%c` token — use `%n` for the category.

```cpp
config.console_pattern = "%x [%l] %v";
config.file_pattern = "%x [%l] [%n] [%t] %$ %!:%# %v";
```

---

## Platform log directories

| Platform | Default directory |
|----------|-------------------|
| Windows | `%LOCALAPPDATA%\VertexNova\logs` |
| macOS | `~/Library/Logs/VertexNova` |
| Linux | `$XDG_DATA_HOME/VertexNova/logs` or `~/.local/share/...` |
| iOS | simulator fallback under Documents; prefer `setAppLogDirectory` on device |
| visionOS / Android / Web | `""` until `setAppLogDirectory` |

```cpp
// Mobile / sandbox — call once with a writable path from the platform:
vne::log::Logging::setAppLogDirectory(files_root);

auto cfg = vne::log::Logging::defaultLoggerConfig();  // console; file_path hint only
cfg.sink = vne::log::LogSinkType::eBoth;
cfg.file_path = vne::log::Logging::defaultLogFilePath("app.log");
vne::log::Logging::configureLogger(cfg);
```

Parent directories are created when the file sink opens (or by `setAppLogDirectory` / `ensureLogDirectoryExists`).

See example `06_platform_logging`.

---

## Advanced

### Multiple loggers

```cpp
vne::log::LoggerConfig physics_config;
physics_config.name = "physics";
physics_config.sink = vne::log::LogSinkType::eBoth;
physics_config.file_path = vne::log::Logging::defaultLogFilePath("physics.log");
vne::log::Logging::configureLogger(physics_config);

VNE_LOG_INFO_L("physics") << "Simulation step";
```

### Async logging

```cpp
config.async = true;
```

Prefer async on render / simulation threads. ERROR (default flush level) and FATAL wait until written. Call `shutdown()` (or `flush()`) before exit so the queue drains.

### Disable console colors

```cpp
vne::log::setColorEnabled(false);
```

Or set the `NO_COLOR` environment variable. On Android, console output goes to **logcat**.
