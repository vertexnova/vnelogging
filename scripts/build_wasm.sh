#!/usr/bin/env bash

#==============================================================================
# Copyright (c) 2026 Ajeet Singh Yadav. All rights reserved.
# Licensed under the Apache License, Version 2.0 (the "License")
#
# Author:    Ajeet Singh Yadav
# Created:   November 2026
#
# Autodoc:   yes
#==============================================================================

# VneLogging WebAssembly / Emscripten Build Script
#
# Builds VneLogging for WebAssembly using Emscripten.
# Emscripten must be installed and activated before calling this script:
#
#   source /path/to/emsdk/emsdk_env.sh
#
# Library type is forced to static (.a), matching CMakeLists.txt for Emscripten.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

BUILD_TYPE="Release"
ACTION="configure_and_build"
LIB_TYPE="static"
JOBS=10
CLEAN=false
WITH_DEV=false
WITH_TESTS=false
WITH_EXAMPLES=false
NO_TESTS=false
NO_EXAMPLES=false
LIBRARY_ONLY=false

usage() {
    echo "Usage: $0 [-t <build_type>] [-a <action>] [-l static] [-clean] [-j <jobs>] [--dev] [--with-tests] [--with-examples] [--no-tests] [--no-examples] [--library-only]"
    echo ""
    echo "Options:"
    echo "  -t <build_type>   Debug|Release|RelWithDebInfo|MinSizeRel  (default: Release)"
    echo "  -a <action>       configure|build|configure_and_build|test"
    echo "  -l <lib_type>     static only (default/forced: static; Emscripten builds .a)"
    echo "  -clean            Remove the build directory first"
    echo "  -j <jobs>         Parallel jobs  (default: 10)"
    echo "  --dev             Enable examples (tests rejected on wasm; requires --no-tests)"
    echo "  --with-tests      Rejected: runnable tests are unsupported on WebAssembly"
    echo "  --with-examples   Build examples"
    echo "  --no-tests        Omit tests (default; required with --dev)"
    echo "  --no-examples     Omit examples (default)"
    echo "  --library-only    Library only"
    echo "  -h|--help         Print this help"
    echo ""
    echo "Note: Runnable tests are unsupported on WebAssembly (suite disabled in"
    echo "      tests/CMakeLists.txt). --with-tests, --dev without --no-tests, and -a test"
    echo "      are rejected. Use --with-examples (or --dev --no-tests) to build examples."
    echo ""
    echo "Prerequisites:"
    echo "  Install Emscripten: https://emscripten.org/docs/getting_started/downloads.html"
    echo "  Activate:  source /path/to/emsdk/emsdk_env.sh"
    exit 1
}

#------------------------------------------------------------------------------
# Options
#------------------------------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case "$1" in
        -t | --build-type) require_value "$1" "${2:-}"; BUILD_TYPE="$2"; shift 2 ;;
        -a | --action) require_value "$1" "${2:-}"; ACTION="$2"; shift 2 ;;
        -l | --lib-type)
            require_value "$1" "${2:-}"
            if [[ "$2" != static ]]; then
                die "Emscripten builds require -l static (got: $2)"
            fi
            LIB_TYPE="static"
            shift 2
            ;;
        -j | --jobs) require_value "$1" "${2:-}"; set_jobs "$2"; shift 2 ;;
        -j*) set_jobs "${1#-j}"; shift ;;
        -clean | --clean) CLEAN=true; shift ;;
        --dev) WITH_DEV=true; shift ;;
        --with-tests) WITH_TESTS=true; shift ;;
        --with-examples) WITH_EXAMPLES=true; shift ;;
        --no-tests) NO_TESTS=true; shift ;;
        --no-examples) NO_EXAMPLES=true; shift ;;
        --library-only) LIBRARY_ONLY=true; shift ;;
        -h | --help) usage ;;
        *) log_error "Unknown option: $1"; usage ;;
    esac
done

# Always static for Emscripten (.a).
LIB_TYPE="static"
resolve_tests_and_examples "$LIBRARY_ONLY" "$WITH_DEV" false "$NO_TESTS" "$NO_EXAMPLES"
if [[ "$WITH_TESTS" == true ]]; then
    die "Runnable tests are not registered for WebAssembly (tests/CMakeLists.txt disables the suite). Omit --with-tests/--dev and do not use -a test."
fi

#------------------------------------------------------------------------------
# Environment checks
#------------------------------------------------------------------------------
check_emscripten() {
    if ! command -v emcc >/dev/null 2>&1; then
        log_error "emcc not found in PATH."
        cat >&2 <<'EOF'

Install Emscripten and activate it:
  git clone https://github.com/emscripten-core/emsdk.git
  cd emsdk
  ./emsdk install latest
  ./emsdk activate latest
  source ./emsdk_env.sh

EOF
        exit 1
    fi

    require_command emcmake "emcmake not found. Make sure the full Emscripten SDK is activated."

    local emcc_ver
    emcc_ver="$(emcc --version | sed -n 1p)"
    echo "Found: $emcc_ver"
}

#------------------------------------------------------------------------------
# Paths and CMake arguments
#------------------------------------------------------------------------------
BUILD_DIR="$PROJECT_ROOT/build/wasm/${LIB_TYPE}/${BUILD_TYPE}"

CMAKE_ARGS=(
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_CXX_STANDARD=20"
    "-DCMAKE_CXX_STANDARD_REQUIRED=ON"
    "-DCMAKE_CXX_EXTENSIONS=OFF"
)
while IFS= read -r flag; do
    [[ -n "$flag" ]] && CMAKE_ARGS+=("$flag")
done < <(logging_cmake_flags)

if command -v ninja >/dev/null 2>&1; then
    CMAKE_GENERATOR="Ninja"
    BUILD_TOOL_DESC="Ninja"
else
    CMAKE_GENERATOR="Unix Makefiles"
    BUILD_TOOL_DESC="make"
fi

run_configure() {
    echo "=== Configuring CMake (Emscripten, $BUILD_TOOL_DESC) in: $BUILD_DIR ==="
    echo "CMake args: ${CMAKE_ARGS[*]}"
    echo ""
    mkdir -p "$BUILD_DIR"
    emcmake cmake -S "$PROJECT_ROOT" -B "$BUILD_DIR" -G "$CMAKE_GENERATOR" "${CMAKE_ARGS[@]}"
}

run_build() {
    echo "=== Building with $BUILD_TOOL_DESC in: $BUILD_DIR ==="
    emmake cmake --build "$BUILD_DIR" --parallel "$JOBS"
}

#------------------------------------------------------------------------------
# Main
#------------------------------------------------------------------------------
echo "=== VneLogging WebAssembly Build Script ==="
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE (forced static for Emscripten)"
print_kv "Action" "$ACTION"
print_kv "Tests" "$WITH_TESTS"
print_kv "Examples" "$WITH_EXAMPLES"
print_kv "Jobs" "$JOBS"
print_kv "Build dir" "$BUILD_DIR"
echo ""

check_emscripten

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR"
fi

case "$ACTION" in
    configure)
        run_configure
        ;;
    build)
        if [[ ! -d "$BUILD_DIR" ]]; then
            run_configure
        fi
        run_build
        ;;
    configure_and_build)
        run_configure
        run_build
        ;;
    test)
        die "Runnable tests are not registered for WebAssembly (tests/CMakeLists.txt disables the suite)."
        ;;
    *)
        log_error "Unknown action: $ACTION"
        usage
        ;;
esac

print_success_banner
echo "Build directory: $BUILD_DIR"
echo "Tests enabled: $WITH_TESTS | Examples enabled: $WITH_EXAMPLES"
