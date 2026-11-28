# Architecture

Layered design:

| Layer | Purpose |
|-------|---------|
| **Logging interface** | High-level API (`Logging`, macros, `LogStream`) |
| **Logger management** | Lifecycle / config (`LogManager`) and registry (`LoggerController`) |
| **Sink layer** | Console (logcat on Android) and file |
| **Formatting** | Patterns, timestamps, `LogCapture` for async call-site `%x` / `%t` |
| **Queue** | Async `LogQueue` → `LogQueueWorker` → `LogDispatcher` |

## Key components

- **Logging** — Static setup (`configureLogger`, paths, `flush` / `shutdown`)
- **LogManager** — Owns logger instances; `replaceLogger` for build-then-publish reconfig
- **LoggerController** — Thread-safe name → logger map (`shared_mutex`, `string_view` lookup)
- **SyncLogger** / **AsyncLogger** — Immediate vs queued delivery
- **LogDispatcher** — Enqueues concrete `LogTask` items (not `std::function` on the hot path); flush/stop are FIFO markers so only the worker touches sinks
- **ConsoleLogSink** / **FileLogSink** — Output (file sink creates parent dirs)

## Async correctness

Producers only `push`. The worker is the sole consumer of tasks (including sink `flush`). `flush()` waits on a promise marker; `stop()`/`shutdown()` push a stop marker so pending messages drain instead of dropping.

For detailed design, see [logging.md](../vertexnova/logging/logging.md) in the repository.
