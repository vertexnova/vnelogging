# Performance

## Benchmark (Apple M3 Pro, Release build, `04_Benchmark`)

| Mode | Throughput | Latency |
|------|------------|---------|
| Synchronous | ~400K logs/sec | ~2.4 μs/log |
| Asynchronous | ~2.2M logs/sec | ~0.4 μs/log |

Async producer path captures wall time + a numeric thread id (no per-log string copy). Queue items are concrete `LogTask` values (no `std::function` heap alloc per message). `%t` formats `"Thread-N"` on the worker only when the pattern asks for it.

Measure with a **Release** build (`-DCMAKE_BUILD_TYPE=Release`). Debug Qt Creator runs are typically ~3–5× slower and are not comparable to README numbers.

## When to use which

| Use case | Mode |
|----------|------|
| Debugging, small apps | Synchronous |
| Production, high throughput | Asynchronous |
| Critical errors | Sync (or set `flush_level` to eError) |

## Tips

- Use `config.async = true` for production / render-thread workloads
- Set `flush_level = LogLevel::eError` so errors flush immediately
- Use `log_level` to filter in production (e.g. eInfo) — disabled macros skip argument evaluation
- Async `%t` / `%x` come from the producer via `LogCapture`, not the worker thread
- Call `Logging::flush()` or `shutdown()` to drain; do not busy-wait on the queue
