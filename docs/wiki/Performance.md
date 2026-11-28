# Performance

## Benchmark (Apple M3 Pro, Release build, `04_Benchmark`)

| Mode | Throughput | Latency |
|------|------------|---------|
| Synchronous | ~400K logs/sec | ~2.4 μs/log |
| Asynchronous | ~2.2M logs/sec | ~0.4 μs/log |

**Always measure with Release** (`-DCMAKE_BUILD_TYPE=Release`). Qt Creator Debug runs are much slower and are not comparable to README numbers.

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
- Call `Logging::flush()` or `shutdown()` to drain async queues before exit
