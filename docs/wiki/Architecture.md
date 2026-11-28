# Architecture

Layered design:

| Layer | Purpose |
|-------|---------|
| **Logging interface** | High-level API (`Logging`, macros, `LogStream`) |
| **Logger management** | Lifecycle / config (`LogManager`) and registry (`LoggerController`) |
| **Sink layer** | Console (logcat on Android) and file |
| **Formatting** | Patterns, timestamps |
| **Queue** | Async `LogQueue` → `LogQueueWorker` → `LogDispatcher` |

## Key components

- **Logging** — Static setup (`configureLogger`, paths, `flush` / `shutdown`)
- **LogManager** — Owns logger instances; `replaceLogger` for build-then-publish reconfig
- **LoggerController** — Thread-safe name → logger map (`shared_mutex`, `string_view` lookup)
- **SyncLogger** / **AsyncLogger** — Immediate vs queued delivery
- **LogDispatcher** — Enqueues work for the async worker; flush drains via the worker then flushes sinks
- **ConsoleLogSink** / **FileLogSink** — Output (file sink creates parent dirs)

For detailed design, see [logging.md](../vertexnova/logging/logging.md) in the repository.
