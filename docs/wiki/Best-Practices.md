# Best Practices

## Logger organization

- Use descriptive logger names: `"physics"`, `"network"`, `"ui"`
- Organize categories hierarchically: `"core.init"`, `"graphics.rendering"`
- Separate concerns with different loggers when sinks or levels differ

## Log levels

| Level | Use for |
|-------|---------|
| TRACE | Function entry/exit, extreme detail |
| DEBUG | Development debugging |
| INFO | Normal operation status |
| WARN | Something unusual but not broken |
| ERROR | Something failed |
| FATAL | Cannot continue — also flushes every logger |

**Tip:** Set `log_level = eInfo` in production to hide DEBUG/TRACE. Disabled levels skip argument evaluation, so leaving `VNE_LOG_DEBUG << ...` in a render loop is cheap when DEBUG is off.

## Flush and shutdown

- Prefer **async** for the render / simulation thread
- ERROR (default flush level) and FATAL wait until the line is on disk/console
- Call `Logging::flush()` before crash dumps or opening an in-app log viewer
- Always call `Logging::shutdown()` once at process exit (and before Windows DLL unload)
- `configureLogger` again for the same name recreates the logger (idempotent, no duplicate sinks)

## Message quality

- Include relevant context
- Avoid logging sensitive data
- Use the stream API for composing messages
- Macros are **statements** (`VNE_LOG_INFO << "x";`), not expressions

## Configuration

- Configure log levels per environment (debug vs release)
- Console-only (vnerhi / vnegfx style) is fine for samples; add file sinks when you need durable logs
- On mobile call `setAppLogDirectory` first; use `defaultLogFilePath("app.log")` (or leave `file_path` empty and let `configureLogger` fill `vne.log`)
- Directories are created when the file sink opens (or via `setAppLogDirectory`)
- Monitor log file sizes (no built-in rotation)
- Disable colors with `vne::log::setColorEnabled(false)` or `NO_COLOR` when the terminal does not support ANSI
