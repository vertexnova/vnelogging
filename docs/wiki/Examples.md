# Examples

Build from the repo root:

```bash
cmake -B build -DBUILD_EXAMPLES=ON
cmake --build build
```

| Example | Binary | Description |
|---------|--------|-------------|
| **01_hello_logging** | `01_HelloLogging` | Basic setup, all levels, stream API |
| **02_subsystem_logging** | `02_SubsystemLogging` | Multiple loggers (physics, render, …) |
| **03_spdlog_integration** | `03_SpdlogIntegration` | vnelogging alongside spdlog |
| **04_benchmark** | `04_Benchmark` | Sync vs async performance |
| **05_multithreaded** | `05_Multithreaded` | Concurrent producers, `%t` / `LogCapture` |
| **06_platform_logging** | `06_PlatformLogging` | Platform log dirs, `setAppLogDirectory`, `defaultLogFilePath` |
| **07_engine_compat_logging** | `07_EngineCompatLogging` | Same console init as vnerhi / vnegfx (no API break) |

```bash
./build/bin/01_HelloLogging
./build/bin/07_EngineCompatLogging
```

Engine samples that already use `configureLogger` + `VNE_LOG_*` remain compatible; new path helpers are optional.

---

**Tutorial:** [Adding Logging](https://learnvertexnova.com/docs/docs/learn/adding-logging/) on the VertexNova Engine docs.
