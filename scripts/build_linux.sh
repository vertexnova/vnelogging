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

# VneLogging Linux Build Script
#
# Builds VneLogging for Linux with GCC or Clang.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

PLATFORM="Linux"

BUILD_TYPE="Debug"
ACTION="configure_and_build"
COMPILER="gcc"
LIB_TYPE="static"
JOBS=10
CLEAN=false
INTERACTIVE_MODE=false
WITH_DEV=false
WITH_TESTS=true
WITH_EXAMPLES=true
NO_TESTS=false
NO_EXAMPLES=false

usage() {
    echo "Usage: $0 [-t <build_type>] [-a <action>] [-c <compiler>] [-l <lib_type>] [-clean] [-interactive] [-j <jobs>] [--dev] [--with-tests] [--with-examples] [--no-tests] [--no-examples] [--library-only]"
    echo "Options:"
    echo "  -t <build_type>    Debug|Release|RelWithDebInfo|MinSizeRel"
    echo "  -a <action>        configure|build|configure_and_build|test"
    echo "  -c <compiler>      gcc or clang"
    echo "  -l <lib_type>      static or shared (default: static). Build dir: build/<lib_type>/..."
    echo "  -clean             Clean the build directory before performing the action"
    echo "  -interactive       Run in interactive mode to choose options"
    echo "  -j <jobs>          Number of parallel jobs (default: 10)"
    echo "  --dev              Enable tests + examples"
    echo "  --with-tests       Build tests"
    echo "  --with-examples    Build examples"
    echo "  --no-tests         Omit tests"
    echo "  --no-examples      Omit examples"
    echo "  --library-only     Library only (no tests or examples)"
    echo ""
    echo "Examples:"
    echo "  $0 -t Debug -a configure_and_build --dev"
    echo "  $0 -c clang -l shared -j 32 --with-examples"
    echo "  $0 -interactive"
    echo "  $0 -t Release -l static -clean"
    exit 1
}

interactive_mode() {
    echo "=== VneLogging Interactive Build Configuration (Linux) ==="
    echo ""
    echo "Detected Platform: $PLATFORM"

    ask_build_type
    ask_menu "Select Compiler:" 1 \
        "GCC (default) - GNU Compiler Collection" \
        "Clang - LLVM Compiler"
    case "$MENU_CHOICE" in
        2) COMPILER="clang" ;;
        *) COMPILER="gcc" ;;
    esac
    ask_lib_type
    ask_action

    echo ""
    if ask_yes_no "Clean build directory before starting?" N; then CLEAN=true; fi
    if ask_yes_no "Enable tests?" Y; then WITH_TESTS=true; else WITH_TESTS=false; fi
    if ask_yes_no "Enable examples?" Y; then WITH_EXAMPLES=true; else WITH_EXAMPLES=false; fi

    echo ""
    echo "=== Configuration Summary ==="
    print_kv "Platform" "$PLATFORM"
    print_kv "Build type" "$BUILD_TYPE"
    print_kv "Lib type" "$LIB_TYPE (build dir: build/$LIB_TYPE/...)"
    print_kv "Compiler" "$COMPILER"
    print_kv "Action" "$ACTION"
    print_kv "Clean" "$CLEAN"
    print_kv "Tests" "$WITH_TESTS"
    print_kv "Examples" "$WITH_EXAMPLES"
    print_kv "Jobs" "$JOBS"
    echo ""
    if ! ask_yes_no "Proceed with this configuration?" Y; then
        echo "Build cancelled."
        exit 0
    fi
}

#------------------------------------------------------------------------------
# Options
#------------------------------------------------------------------------------
LIBRARY_ONLY=false
while [[ $# -gt 0 ]]; do
    case "$1" in
        -t | --build-type) require_value "$1" "${2:-}"; BUILD_TYPE="$2"; shift 2 ;;
        -a | --action) require_value "$1" "${2:-}"; ACTION="$2"; shift 2 ;;
        -c | --compiler) require_value "$1" "${2:-}"; COMPILER="$2"; shift 2 ;;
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
case "$COMPILER" in
    gcc)   COMPILER_VERSION="$(gcc_version)";   C_COMPILER=gcc;   CXX_COMPILER=g++     ;;
    clang) COMPILER_VERSION="$(clang_version)"; C_COMPILER=clang; CXX_COMPILER=clang++ ;;
    *) die "Unsupported compiler: $COMPILER" ;;
esac
echo "$PLATFORM :: $COMPILER-${COMPILER_VERSION}"

BUILD_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/build-linux-$COMPILER-${COMPILER_VERSION}"

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR"
fi

CMAKE_ARGS=(
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_C_COMPILER=$C_COMPILER"
    "-DCMAKE_CXX_COMPILER=$CXX_COMPILER"
)
while IFS= read -r flag; do
    [[ -n "$flag" ]] && CMAKE_ARGS+=("$flag")
done < <(logging_cmake_flags)

#------------------------------------------------------------------------------
# Build
#------------------------------------------------------------------------------
echo "=== VneLogging Linux Build Script ==="
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE"
print_kv "Compiler" "$COMPILER-${COMPILER_VERSION}"
print_kv "Action" "$ACTION"
print_kv "Tests" "$WITH_TESTS"
print_kv "Examples" "$WITH_EXAMPLES"
print_kv "Jobs" "$JOBS"
echo ""

case "$ACTION" in
    configure)
        cmake_configure "$BUILD_DIR" "" "${CMAKE_ARGS[@]}"
        ;;
    build | configure_and_build)
        cmake_configure "$BUILD_DIR" "" "${CMAKE_ARGS[@]}"
        cmake_build "$BUILD_DIR"
        ;;
    test)
        if [[ "$WITH_TESTS" != true ]]; then
            die "Tests are disabled. Reconfigure with --with-tests or --dev."
        fi
        cmake_configure "$BUILD_DIR" "" "${CMAKE_ARGS[@]}"
        cmake_build "$BUILD_DIR"
        run_ctest "$BUILD_DIR"
        ;;
    *)
        log_error "Unknown action: $ACTION"
        usage
        ;;
esac

print_success_banner
echo "Build directory: $BUILD_DIR"
echo "Tests enabled: $WITH_TESTS | Examples enabled: $WITH_EXAMPLES"
