# VneLogging Scripts

Build scripts for Linux, macOS, iOS, visionOS, Android, Windows, and WebAssembly, plus
formatting and documentation helpers. Every bash and Python script prints its full option
list with `-h`.

## Layout

| Path | Contents |
|------|----------|
| `scripts/` | Platform builds (`build_*.sh` / `.py`), `format.sh` + `clang_formatter.py` |
| `scripts/lib/` | Shared bash helpers (`common.sh`): logging, option parsing, CMake and Xcode steps |
| `scripts/ci/` | CI-only helpers (install-tree verify, release artifact slug) |
| `scripts/tools/` | Docs generation |

Day-to-day entry points (platform builds and formatting) stay at `scripts/` so the commands
stay short. Everything else is grouped by role.

Scripts work from any directory: bash scripts find the repository root through
`lib/common.sh`, Python scripts from their own location.

---

## Formatting

### `format.sh` / `clang_formatter.py`

```bash
./scripts/format.sh            # reformat everything in place
./scripts/format.sh --check    # check only; exit 1 when a file needs formatting (what CI runs)
```

`format.sh` runs `clang_formatter.py all`, which formats C/C++ under `src/`, `include/`,
`tests/`, and `examples/`. It uses the repository [`.clang-format`](../.clang-format) and
prefers LLVM clang-format 17 (CI version). Apple's clang-format is skipped when a
CI-compatible binary is found.

```bash
python3 scripts/clang_formatter.py src
python3 scripts/clang_formatter.py --file src/vertexnova/logging/logging.cpp
python3 scripts/clang_formatter.py all --dry-run --verbose
```

---

## Build Scripts

All bash build scripts share these options: `-t` build type
(`Debug|Release|RelWithDebInfo|MinSizeRel`), `-a` action, `-l` lib type (`static|shared`,
default `static`), `-j` jobs, `-clean`, `--dev` (tests + examples), `--with-tests`,
`--with-examples`, `--no-tests`, `--no-examples`, `--library-only`, `-h`. Use `-clean` after
toggling test or example flags, because CMake caches them.

Scripts always pass `-DVNE_LOGGING_DEV=OFF` with explicit `-DBUILD_TESTS` /
`-DVNE_LOGGING_TESTS` / `-DBUILD_EXAMPLES` so `--no-tests`, `--no-examples`, and
`--library-only` take effect (CMake's top-level `VNE_LOGGING_DEV=ON` would otherwise FORCE
them on).

### Linux (`build_linux.sh`)

```bash
./scripts/build_linux.sh -t Debug -a configure_and_build --dev
./scripts/build_linux.sh -c clang -j 20 -t Release --with-examples
./scripts/build_linux.sh -interactive
./scripts/build_linux.sh -clean -t Debug
```

Tests and examples are on by default. Extra options: `-c gcc|clang`, `-interactive`.
Actions: `configure | build | configure_and_build | test`.

Output: `build/<lib>/<type>/build-linux-<compiler>-<version>/`.

### macOS (`build_macos.sh`)

```bash
./scripts/build_macos.sh -t Debug -a configure_and_build --dev
./scripts/build_macos.sh -t Release -a test --with-tests --no-examples
./scripts/build_macos.sh -t Release --library-only
./scripts/build_macos.sh -xcode-only -t Debug -clean
```

Command-line builds omit tests and examples unless `--dev`, `--with-tests`, or
`--with-examples` is given; `-xcode` / `-xcode-only` turn both on unless `--library-only` is
passed. Extra options: `-xcode`, `-xcode-only`, `-interactive`, `--library-only`.
Actions: `configure | build | configure_and_build | test | xcode | xcode_build`.

Output: `build/<lib>/<type>/build-macos-clang-<ver>/` and `xcode-macos-clang-<ver>/`.

### iOS (`build_ios.sh`)

```bash
./scripts/build_ios.sh -xcode-only -t Debug
./scripts/build_ios.sh -t Release -device -deployment-target 15.0
./scripts/build_ios.sh -simulator -a configure_and_build --library-only
```

Uses the Xcode generator. Extra options: `-simulator` (default) / `-device`,
`-deployment-target` (default `15.0`), `-xcode`, `-xcode-only`, `--library-only`.
Actions: `configure | build | configure_and_build | test | xcode | xcode_build`.

### visionOS (`build_visionos.sh`)

```bash
./scripts/build_visionos.sh -xcode-only -t Debug
./scripts/build_visionos.sh -device -deployment-target 1.0 --library-only
```

Same shape as iOS. Requires `xros` / `xrsimulator` SDKs. Default deployment target: `1.0`.

### Android (`build_android.sh`)

```bash
./scripts/build_android.sh -t Release -abi arm64-v8a -api 24
./scripts/build_android.sh -t Debug -abi x86_64 -l shared --with-tests
```

Library-focused NDK build (no Gradle/APK scaffolding). Discovers
`ANDROID_NDK_ROOT` / `ANDROID_NDK_HOME` / `ANDROID_HOME`. Supports `-abi arm64-v8a|x86_64`,
`-api 24` (default). Actions: `configure | build | configure_and_build`.

### WebAssembly (`build_wasm.sh`)

```bash
source /path/to/emsdk/emsdk_env.sh
./scripts/build_wasm.sh -t Release -a configure_and_build
./scripts/build_wasm.sh -t Release --with-tests
```

Requires an activated Emscripten SDK (`emcc` / `EMSDK` on PATH). Forces `-l static`
(matching CMake's Emscripten `.a` rule). Does not auto-install emsdk.

Output: `build/wasm/static/<type>/`.

### Windows (`build_windows.sh` / `build_windows.py`)

```bash
# From a VS Developer shell / Git Bash with cl on PATH:
./scripts/build_windows.sh -t Release -a configure_and_build --with-tests
python scripts/build_windows.py -t Debug --dev
```

Does not hardcode a Visual Studio year — CMake picks the installed VS. Non-VS
`CMAKE_GENERATOR` values are cleared when passing `-A x64`.

Output: `build/<lib>/<type>/build-windows-cl-<version>/`.

---

## CI Helpers (`scripts/ci/`)

### `verify_vnelogging_package.sh`

Smoke-tests an install prefix with a clean `find_package(VneLogging CONFIG)` consumer:

```bash
bash scripts/ci/verify_vnelogging_package.sh /path/to/install /path/to/repo
```

### `artifact_detail.sh`

Computes `ARTIFACT_DETAIL=<slug>` for release tarball names (writes to `GITHUB_ENV` when set):

```bash
./scripts/ci/artifact_detail.sh macos
./scripts/ci/artifact_detail.sh windows
ANDROID_PLATFORM=android-24 ./scripts/ci/artifact_detail.sh android
```

Windows slugs detect MSVC/VS version (`msvc19.XX-x64`, `vs2026-x64`, …) instead of a fixed
`vs2022-x64`.

---

## Tools (`scripts/tools/`)

### `generate-docs.sh`

```bash
./scripts/tools/generate-docs.sh           # API docs + link check + coverage
./scripts/tools/generate-docs.sh --api-only
./scripts/tools/generate-docs.sh --validate
```

Configures CMake with `-DENABLE_DOXYGEN=ON` and builds the `doc_doxygen` target.
