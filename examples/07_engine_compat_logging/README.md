# 07 — Engine-compatible logging

Shows the **same** initialisation pattern used by `vnerhi` and `vnegfx` samples:

- `LoggerConfig` with `sink = eConsole`
- `Logging::configureLogger(config)`
- `CREATE_VNE_LOGGER_CATEGORY` + `VNE_LOG_*`
- `Logging::shutdown()`

## Compatibility

Existing engine code does **not** need changes for current vnelogging APIs.
`defaultLogFilePath`, `setAppLogDirectory`, and empty-`file_path` resolution are
additive; engines can adopt them later for file logs.

## Run

```bash
./bin/07_EngineCompatLogging
```
