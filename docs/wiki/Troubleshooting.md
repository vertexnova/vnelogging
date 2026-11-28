# Troubleshooting

## No output / wrong level

- Check `config.log_level` — messages below this level are filtered (and streamed args are not evaluated)
- Ensure `Logging::configureLogger(config)` is called before any log macros
- Ensure `CREATE_VNE_LOGGER_CATEGORY` is in scope
- On Android, console output goes to **logcat** (stdout/stderr are often discarded)

## Colors show as escape codes

```cpp
vne::log::setColorEnabled(false);
```

Or set the `NO_COLOR` environment variable.

## Log file not created

- Ensure `config.sink` is `eFile` or `eBoth`
- Prefer `Logging::defaultLogFilePath("app.log")`, or leave `file_path` empty to resolve `vne.log` under the platform/app dir
- On iOS / visionOS / Android / Web, call `Logging::setAppLogDirectory(...)` with a writable path first
- Parent directories are created when the file sink opens; you can also call `ensureLogDirectoryExists`

## Async logs missing on exit

Always call `Logging::shutdown()` before exit (and before unloading a Windows DLL). It drains the async queue and closes files. Use `Logging::flush()` to drain without shutting down. `VNE_LOG_FATAL` also flushes every registered logger.

## Link errors

- Ensure `target_link_libraries(your_target PRIVATE vne::logging)` is set
- Use `--recursive` when cloning: `git clone --recursive ...`

## Known limitations

- **Patterns while logging**: change patterns / sink config before concurrent logging. Runtime pattern changes are not synchronized.
- **Windows non-ASCII paths**: file paths use the narrow/UTF-8 `ofstream` path; usernames with non-ASCII characters may need a short ASCII path.
- **No log rotation**: long sessions can grow the log file without bound — rotate externally if needed.
- **Macros are statements**: `VNE_LOG_INFO << "x"` uses a for-init early-out. Do not use macros as expressions (ternaries, comma operators, etc.).
- **Legacy consoles**: ANSI colors may print escape codes; disable with `setColorEnabled(false)` or `NO_COLOR`.
- **Unbounded async queue**: under extreme log storms the queue can grow until memory pressure — prefer filtering with `log_level` and avoid TRACE in production.
