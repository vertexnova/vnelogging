# 06 — Platform Logging

Cross-platform log directory resolution and file logging.

## What this shows

- `Logging::getPlatformSpecificLogDirectory()` / `getLogDirectory()`
- `Logging::setAppLogDirectory(path)` for sandboxed platforms
- `Logging::defaultLogFilePath("name.log")` to join dir + filename
- Choosing `eBoth` when a writable directory is available

Desktop builds get a standalone binary. iOS / visionOS / Android / Web need the
app to call `setAppLogDirectory` with a writable path first — bridging snippets
are in `main.cpp`.

## Run

```bash
./build/bin/06_PlatformLogging
```

## Related

- Engine console-only init (no file path): [07_engine_compat_logging](../07_engine_compat_logging)
- Wiki: [User Guide — Platform log directories](../../docs/wiki/User-Guide.md#platform-log-directories)
