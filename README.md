<p align="center">
  <img src="icons/vertexnova_logo_medallion_with_text.svg" alt="VertexNova Logging" width="320"/>
</p>

<p align="center">
  <strong>A modern, high-performance C++ logging library</strong>
</p>

<p align="center">
  <a href="https://github.com/vertexnova/vnelogging/actions/workflows/ci.yml">
    <img src="https://github.com/vertexnova/vnelogging/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"/>
  </a>
  <a href="https://codecov.io/gh/vertexnova/vnelogging">
    <img src="https://codecov.io/gh/vertexnova/vnelogging/branch/main/graph/badge.svg" alt="Coverage"/>
  </a>
  <img src="https://img.shields.io/badge/C%2B%2B-17%2F20-blue.svg" alt="C++ Standard"/>
  <img src="https://img.shields.io/badge/license-Apache%202.0-green.svg" alt="License"/>
</p>

---

## About

**vnelogging** is a lightweight, thread-safe logging library designed for high-performance C++ applications — especially real-time 3D visualization and graphics engines. It provides both synchronous and asynchronous logging modes, multiple output sinks, and a clean stream-based API.

This library is the **first component** of [VertexNova](https://github.com/vertexnova) — a multi-backend game/graphics engine I'm building from scratch. The logging system needed to be fast, flexible, and production-ready before building the rest of the engine on top of it.

## Built for real-time 3D apps

- **Free when disabled** — `VNE_LOG_DEBUG << expensive()` never evaluates `expensive()` if DEBUG is below the current level. Safe to leave in hot render paths.
- **Async does not block the render thread** — messages are queued; only ERROR/FATAL (and explicit `flush()` / `shutdown()`) wait until the line is written.
- **Millisecond timestamps** — `%x` formats as `YYYY-MM-DD HH:MM:SS.mmm` for frame-level debugging.
- **Call-site thread IDs** — async logs keep the producer thread's `%t`, not the worker's.
- **Desktop, mobile, and web** — console + file on desktop; Android console routes to logcat; iOS/visionOS/Web use `setAppLogDirectory` for writable paths.

## Features

- **Dual Logging Modes**: Synchronous for debugging, asynchronous for production
- **Multiple Sinks**: Console (with colors) and file output
- **Thread-Safe**: Safe concurrent logging from multiple threads
- **Stream API**: Familiar `<<` operator for composing messages
- **Customizable Patterns**: Configure timestamp, level, thread ID, and more
- **Multiple Loggers**: Create separate loggers for different subsystems
- **Cross-Platform**: Linux, macOS, Windows, Android, iOS/visionOS, Web

## Installation

### Option 1: Git Submodule (Recommended)

```bash
# Add as submodule
git submodule add https://github.com/vertexnova/vnelogging.git external/vnelogging

# In your CMakeLists.txt
add_subdirectory(external/vnelogging)
target_link_libraries(your_target PRIVATE vne::logging)
```

### Option 2: FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    vnelogging
    GIT_REPOSITORY https://github.com/vertexnova/vnelogging.git
    GIT_TAG main
)
FetchContent_MakeAvailable(vnelogging)
target_link_libraries(your_target PRIVATE vne::logging)
```

### Option 3: System Install

```bash
git clone --recursive https://github.com/vertexnova/vnelogging.git
cd vnelogging
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build
sudo cmake --install build

# In your project's CMakeLists.txt — use CONFIG mode so CMake loads
# <prefix>/lib/cmake/VneLogging/VneLoggingConfig.cmake (discovered via CMAKE_PREFIX_PATH).
# Plain find_package(VneLogging) uses MODULE mode and looks for FindVneLogging.cmake on
# CMAKE_MODULE_PATH only; it does not search lib/cmake/VneLogging/.
find_package(VneLogging CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE vne::logging)
```

If you installed to a **custom prefix** (not already on CMake’s search path), point consumers at it before `find_package`:

```cmake
list(APPEND CMAKE_PREFIX_PATH "/path/to/your/prefix")
find_package(VneLogging CONFIG REQUIRED)
```

## Building

```bash
git clone --recursive https://github.com/vertexnova/vnelogging.git
cd vnelogging
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### CMake Options

| Option | Default | Description |
|--------|---------|-------------|
| `BUILD_TESTS` | `ON` | Build unit tests |
| `BUILD_EXAMPLES` | `OFF` | Build example applications |
| `ENABLE_COVERAGE` | `OFF` | Enable code coverage (Debug only) |

## Quick Start

```cpp
#include <vertexnova/logging/logging.h>

namespace {
CREATE_VNE_LOGGER_CATEGORY("app")
}  // namespace

int main() {
    // Configure logger
    vne::log::LoggerConfig config;
    config.name = vne::log::kDefaultLoggerName;
    config.sink = vne::log::LogSinkType::eBoth;
    config.file_path = "app.log";
    config.log_level = vne::log::LogLevel::eDebug;
    
    vne::log::Logging::configureLogger(config);
    
    // Log messages
    VNE_LOG_INFO << "Application started";
    VNE_LOG_DEBUG << "Processing " << item_count << " items";
    VNE_LOG_ERROR << "Failed to load: " << filename;
    
    vne::log::Logging::shutdown();
    return 0;
}
```

## Examples

| Example | Description |
|---------|-------------|
| [01_hello_logging](examples/01_hello_logging) | Getting started with basic logging |
| [02_subsystem_logging](examples/02_subsystem_logging) | Multiple loggers for different subsystems |
| [03_spdlog_integration](examples/03_spdlog_integration) | Using vnelogging alongside spdlog |
| [04_benchmark](examples/04_benchmark) | Performance comparison: sync vs async |
| [05_multithreaded](examples/05_multithreaded) | Thread-safe logging from concurrent threads |
| [06_platform_logging](examples/06_platform_logging) | Platform log dirs, `setAppLogDirectory`, `defaultLogFilePath` |
| [07_engine_compat_logging](examples/07_engine_compat_logging) | Same console init as vnerhi / vnegfx (no consumer API break) |

Build examples with:

```bash
cmake -B build -DBUILD_EXAMPLES=ON
cmake --build build
./build/bin/01_HelloLogging
```

Engine samples in **vnerhi** / **vnegfx** that already call `configureLogger` + `VNE_LOG_*` keep working without source changes.

## Performance

Benchmarked on Apple M3 Pro (Release build, `04_Benchmark`, file sink):

| Mode | Throughput | Latency |
|------|------------|---------|
| Synchronous | ~400K logs/sec | ~2.4 μs/log |
| Asynchronous | ~2.2M logs/sec | ~0.4 μs/log |

## API Design

The library follows modern C++ design principles:

- **RAII**: Automatic resource management via `LogStream` destructor
- **Interface Segregation**: `ILogger` and `ILogSink` abstract interfaces
- **Composition**: Loggers compose sinks, not inherit from them
- **Thread Safety**: All public APIs are thread-safe by default

### Macro-Based API

```cpp
VNE_LOG_INFO << "Message";           // Default logger
VNE_LOG_DEBUG_L("physics") << "Msg"; // Named logger
```

### Programmatic API

```cpp
vne::log::Logging::configureLogger(config);
vne::log::Logging::setLogLevel("physics", vne::log::LogLevel::eDebug);
vne::log::Logging::flush();  // drain async queues without shutting down
auto logger = vne::log::Logging::getLogger("physics");
```

## Library Type

The library builds as a **static library** by default (`libvnelogging.a` / `vnelogging.lib`).

| Platform | Library File |
|----------|--------------|
| Linux/macOS | `lib/libvnelogging.a` |
| Windows | `lib/vnelogging.lib` |

### Why Static?

- **Zero runtime dependencies**: Single binary deployment
- **Link-time optimization**: Better inlining and dead code elimination
- **Simpler deployment**: No DLL/SO versioning issues
- **Game engine use case**: Typically statically linked for performance

## Documentation

- [Wiki](https://github.com/vertexnova/vnelogging/wiki) — User guide, quick start, API reference
- [API Documentation](docs/README.md) — Generated with Doxygen
- [Architecture](docs/vertexnova/logging/logging.md) — Design and components
- [Coding Guidelines](CODING_GUIDELINES.md) — Project conventions

## Platform Support

| Platform | Status | Notes |
|----------|--------|-------|
| Linux | Tested | GCC 9+, Clang 10+ |
| macOS | Tested | Xcode 12+, Apple Clang |
| Windows | Tested | MSVC 2019+, MinGW |
| iOS | Supported | Xcode toolchain |
| Android | Supported | NDK r21+ |
| Web | Supported | Emscripten |

**Note on Console Colors:** ANSI color codes are enabled by default. Some terminals (like Xcode debugger) may display raw escape codes. To disable colors:
```cpp
vne::log::setColorEnabled(false);  // Programmatic
```
Or set the `NO_COLOR` environment variable.

## Requirements

- C++17 or later (C++20 preferred)
- CMake 3.19+
- Compiler: GCC 9+, Clang 10+, MSVC 2019+

## License

Apache License 2.0 — See [LICENSE](LICENSE) for details.

---

<p align="center">
  Part of the <a href="https://github.com/vertexnova">VertexNova</a> project
</p>
