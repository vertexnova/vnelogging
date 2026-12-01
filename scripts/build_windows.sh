#!/usr/bin/env bash

#==============================================================================
# Copyright (c) 2026 Ajeet Singh Yadav. All rights reserved.
# Licensed under the Apache License, Version 2.0 (the "License")
#
# Author:    Ajeet Singh Yadav
# Created:   January 2025
#
# Autodoc:   yes
#==============================================================================

# VneLogging Windows Build Script (Git Bash / WSL)
#
# Builds VneLogging for Windows with the Visual Studio generator. Run it from a
# shell that has the MSVC environment (cl on PATH). See also build_windows.py.
# Does not hardcode a VS year — CMake selects the newest installed Visual Studio.
# Non-VS CMAKE_GENERATOR values are unset when passing -A x64.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

PLATFORM="Windows"
COMPILER="cl"

BUILD_TYPE="Debug"
ACTION="configure_and_build"
LIB_TYPE="static"
JOBS=10
CLEAN=false
INTERACTIVE_MODE=false
WITH_DEV=false
WITH_TESTS=false
WITH_EXAMPLES=false
NO_TESTS=false
NO_EXAMPLES=false
LIBRARY_ONLY=false

usage() {
    echo "Usage: $0 [-t <build_type>] [-a <action>] [-l <lib_type>] [-clean] [-interactive] [-j <jobs>] [--dev] [--with-tests] [--with-examples]"
    echo "  -t <build_type>  Debug|Release|RelWithDebInfo|MinSizeRel"
    echo "  -a <action>      configure|build|configure_and_build|test"
    echo "  -l <lib_type>    static|shared (default: static). Build dir: build/<lib_type>/..."
    echo "  -clean           Clean build directory first"
    echo "  -interactive     Interactive mode"
    echo "  -j <jobs>        Parallel jobs (default: 10)"
    echo "  --dev            Enable tests + examples"
    echo "  --with-tests     Build tests"
    echo "  --with-examples  Build examples"
    echo "  --no-tests       Omit tests"
    echo "  --no-examples    Omit examples"
    echo "  --library-only   Library only"
    exit 1
}

interactive_mode() {
    echo "=== VneLogging Interactive Build Configuration (Windows) ==="
    echo "Detected Platform: $PLATFORM"

    ask_build_type
    ask_lib_type
    ask_action
    echo ""
    if ask_yes_no "Enable tests?" N; then WITH_TESTS=true; else WITH_TESTS=false; fi
    if ask_yes_no "Enable examples?" N; then WITH_EXAMPLES=true; else WITH_EXAMPLES=false; fi
    if ask_yes_no "Clean build directory before starting?" N; then CLEAN=true; fi
    local reply
    read -r -p "Number of parallel jobs (default: $JOBS): " reply
    if [[ "$reply" =~ ^[0-9]+$ ]]; then
        JOBS="$reply"
    fi

    echo ""
    echo "=== Configuration Summary ==="
    print_kv "Platform" "$PLATFORM"
    print_kv "Build type" "$BUILD_TYPE"
    print_kv "Lib type" "$LIB_TYPE"
    print_kv "Action" "$ACTION"
    print_kv "Tests" "$WITH_TESTS"
    print_kv "Examples" "$WITH_EXAMPLES"
    print_kv "Clean" "$CLEAN"
    print_kv "Jobs" "$JOBS"
    if ! ask_yes_no "Proceed?" Y; then
        echo "Build cancelled."
        exit 0
    fi
}

# cl_version: "19.40.33811" from the cl banner, else the Visual Studio year, else "unknown".
cl_version() {
    local banner version
    banner="$(cl 2>&1 || true)"
    version="$(sed -nE 's/.*Version ([0-9][0-9.]*).*/\1/p' <<<"$banner" | sed -n 1p)"
    if [[ -z "$version" ]]; then
        if [[ -d "/c/Program Files/Microsoft Visual Studio/18" || -d "/c/Program Files/Microsoft Visual Studio/2026" ]]; then
            version="2026"
        elif [[ -d "/c/Program Files/Microsoft Visual Studio/2022" ]]; then
            version="2022"
        elif [[ -d "/c/Program Files/Microsoft Visual Studio/2019" ]]; then
            version="2019"
        fi
    fi
    echo "${version:-unknown}"
}

# windows_cmake_configure: like cmake_configure but with -A x64 and no hardcoded -G.
# Unsets non-Visual-Studio CMAKE_GENERATOR so -A x64 is valid.
windows_cmake_configure() {
    local build_dir="$1"
    shift
    echo "Configuring CMake (Visual Studio, auto-detect) in: ${build_dir}"
    echo "CMake arguments: -A x64 $*"
    (
        if [[ -n "${CMAKE_GENERATOR:-}" && "${CMAKE_GENERATOR}" != "Visual Studio "* ]]; then
            unset CMAKE_GENERATOR
        fi
        cmake -S "$PROJECT_ROOT" -B "$build_dir" -A x64 "$@"
    )
}

#------------------------------------------------------------------------------
# Options
#------------------------------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case "$1" in
        -t | --build-type) require_value "$1" "${2:-}"; BUILD_TYPE="$2"; shift 2 ;;
        -a | --action) require_value "$1" "${2:-}"; ACTION="$2"; shift 2 ;;
        -l | --lib-type) require_value "$1" "${2:-}"; LIB_TYPE="$2"; shift 2 ;;
        -j | --jobs) require_value "$1" "${2:-}"; set_jobs "$2"; shift 2 ;;
        -j*) set_jobs "${1#-j}"; shift ;;
        -clean | --clean) CLEAN=true; shift ;;
        -interactive | --interactive) INTERACTIVE_MODE=true; shift ;;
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

resolve_tests_and_examples "$LIBRARY_ONLY" "$WITH_DEV" false "$NO_TESTS" "$NO_EXAMPLES"
validate_lib_type "$LIB_TYPE"

if [[ "$INTERACTIVE_MODE" == true ]]; then
    interactive_mode
fi

#------------------------------------------------------------------------------
# Toolchain and paths
#------------------------------------------------------------------------------
require_command cl "Visual Studio compiler 'cl' not found in PATH. Run this script from a Visual Studio Developer Command Prompt."
require_command cmake "CMake not found in PATH"

COMPILER_VERSION="$(cl_version)"
echo "$PLATFORM :: $COMPILER-${COMPILER_VERSION}"

BUILD_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/build-windows-$COMPILER-${COMPILER_VERSION}"

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR"
fi

CMAKE_ARGS=(
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_C_COMPILER=cl"
    "-DCMAKE_CXX_COMPILER=cl"
)
while IFS= read -r flag; do
    [[ -n "$flag" ]] && CMAKE_ARGS+=("$flag")
done < <(logging_cmake_flags)

#------------------------------------------------------------------------------
# Build
#------------------------------------------------------------------------------
echo "=== VneLogging Windows Build Script ==="
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE"
print_kv "Action" "$ACTION"
print_kv "Tests" "$WITH_TESTS"
print_kv "Examples" "$WITH_EXAMPLES"
print_kv "Jobs" "$JOBS"
echo ""

case "$ACTION" in
    configure)
        windows_cmake_configure "$BUILD_DIR" "${CMAKE_ARGS[@]}"
        ;;
    build | configure_and_build)
        windows_cmake_configure "$BUILD_DIR" "${CMAKE_ARGS[@]}"
        cmake_build "$BUILD_DIR" --config "$BUILD_TYPE"
        ;;
    test)
        if [[ "$WITH_TESTS" != true ]]; then
            die "Tests are disabled. Reconfigure with --with-tests or --dev."
        fi
        windows_cmake_configure "$BUILD_DIR" "${CMAKE_ARGS[@]}"
        cmake_build "$BUILD_DIR" --config "$BUILD_TYPE"
        run_ctest "$BUILD_DIR" -C "$BUILD_TYPE"
        ;;
    *)
        log_error "Unknown action: $ACTION"
        usage
        ;;
esac

print_success_banner
echo "Build directory: $BUILD_DIR"
echo "Tests enabled: $WITH_TESTS | Examples enabled: $WITH_EXAMPLES"
