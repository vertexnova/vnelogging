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

# VneLogging macOS Build Script
#
# Builds VneLogging for macOS with optional Xcode project generation.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

PLATFORM="Darwin"
COMPILER="clang"

BUILD_TYPE="Debug"
ACTION="configure_and_build"
LIB_TYPE="static"
JOBS=10
CLEAN=false
INTERACTIVE_MODE=false
GENERATE_XCODE=false
XCODE_ONLY=false
WITH_DEV=false
WITH_TESTS=false
WITH_EXAMPLES=false
LIBRARY_ONLY=false
NO_TESTS=false
NO_EXAMPLES=false

usage() {
    echo "Usage: $0 [-t <build_type>] [-a <action>] [-l <lib_type>] [-clean] [-interactive] [-j <jobs>] [-xcode] [-xcode-only] [--dev] [--with-tests] [--with-examples] [--library-only]"
    echo "Options:"
    echo "  -t <build_type>    Debug|Release|RelWithDebInfo|MinSizeRel"
    echo "  -a <action>        configure|build|configure_and_build|test|xcode|xcode_build"
    echo "  -l <lib_type>      static|shared (default: static). Build dir: build/<lib_type>/..."
    echo "  -clean             Clean build and xcode directories first"
    echo "  -interactive       Interactive mode"
    echo "  -j <jobs>          Parallel jobs (default: 10)"
    echo "  -xcode             Also generate a dedicated Xcode project directory"
    echo "  -xcode-only        Only generate the dedicated Xcode project directory"
    echo "  --dev              Enable tests + examples"
    echo "  --with-tests       Build tests"
    echo "  --with-examples    Build examples"
    echo "  --no-tests         Omit tests (overrides -xcode defaults)"
    echo "  --no-examples      Omit examples (overrides -xcode defaults)"
    echo "  --library-only     Library-only Xcode project (no tests or examples)"
    echo ""
    echo "Samples/tests in Xcode:"
    echo "  -xcode / -xcode-only enables tests + examples by default (use --library-only to skip)."
    echo "  Command-line builds omit them unless --dev, --with-tests, or --with-examples is set."
    echo "  Re-run with -clean after changing these flags (CMake cache)."
    echo ""
    echo "Examples:"
    echo "  $0 -xcode-only -t Debug -clean"
    echo "  $0 -t Debug -a configure_and_build --dev"
    echo "  $0 -t Release --library-only"
    echo "  $0 -t Release -a test --with-tests --no-examples"
    exit 1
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
        -xcode | --xcode) GENERATE_XCODE=true; shift ;;
        -xcode-only | --xcode-only) XCODE_ONLY=true; ACTION="xcode"; shift ;;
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

# Xcode IDE workflows include runnable targets unless opted out.
XCODE_REQUESTED=false
if [[ "$GENERATE_XCODE" == true || "$XCODE_ONLY" == true || "$ACTION" == xcode ]]; then
    XCODE_REQUESTED=true
fi
resolve_tests_and_examples "$LIBRARY_ONLY" "$WITH_DEV" "$XCODE_REQUESTED" "$NO_TESTS" "$NO_EXAMPLES"
validate_lib_type "$LIB_TYPE"

if [[ "$INTERACTIVE_MODE" == true ]]; then
    echo "=== VneLogging Interactive Build Configuration (macOS) ==="
    ask_build_type
    ask_lib_type
    ask_action
    if ask_yes_no "Enable examples?" N; then WITH_EXAMPLES=true; else WITH_EXAMPLES=false; fi
    if ask_yes_no "Enable tests?" N; then WITH_TESTS=true; else WITH_TESTS=false; fi
fi

#------------------------------------------------------------------------------
# Toolchain and paths
#------------------------------------------------------------------------------
COMPILER_VERSION="$(clang_version)"
echo "$PLATFORM :: $COMPILER-${COMPILER_VERSION}"

BUILD_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/build-macos-$COMPILER-${COMPILER_VERSION}"
XCODE_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/xcode-macos-$COMPILER-${COMPILER_VERSION}"

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR" "$XCODE_DIR"
fi

CMAKE_ARGS=(
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_C_COMPILER=clang"
    "-DCMAKE_CXX_COMPILER=clang++"
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=10.15"
    "-DCMAKE_CXX_STANDARD=20"
    "-DCMAKE_CXX_STANDARD_REQUIRED=ON"
    "-DCMAKE_CXX_EXTENSIONS=OFF"
)
while IFS= read -r flag; do
    [[ -n "$flag" ]] && CMAKE_ARGS+=("$flag")
done < <(logging_cmake_flags)

#------------------------------------------------------------------------------
# Build
#------------------------------------------------------------------------------
echo "=== VneLogging macOS Build Script ==="
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE"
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
        if [[ "$GENERATE_XCODE" == true ]]; then
            cmake_configure "$XCODE_DIR" Xcode "${CMAKE_ARGS[@]}"
        fi
        ;;
    test)
        if [[ "$WITH_TESTS" != true ]]; then
            die "Tests are disabled. Reconfigure with --with-tests or --dev."
        fi
        cmake_configure "$BUILD_DIR" "" "${CMAKE_ARGS[@]}"
        cmake_build "$BUILD_DIR"
        run_ctest "$BUILD_DIR"
        ;;
    xcode_build)
        cmake_configure "$BUILD_DIR" Xcode "${CMAKE_ARGS[@]}"
        xcode_build "$BUILD_DIR" "$BUILD_TYPE"
        ;;
    xcode | xcode-only)
        cmake_configure "$XCODE_DIR" Xcode "${CMAKE_ARGS[@]}"
        ;;
    *)
        log_error "Unknown action: $ACTION"
        usage
        ;;
esac

print_success_banner
if [[ "$ACTION" == xcode || "$ACTION" == xcode-only ]]; then
    echo "Xcode project generated in: $XCODE_DIR"
    echo "To open in Xcode: open $XCODE_DIR/*.xcodeproj"
else
    echo "Build directory: $BUILD_DIR"
    if [[ "$GENERATE_XCODE" == true ]]; then
        echo "Xcode project also in: $XCODE_DIR"
        echo "To open: open $XCODE_DIR/*.xcodeproj"
    fi
fi
echo ""
if [[ "$WITH_TESTS" == true || "$WITH_EXAMPLES" == true ]]; then
    echo "Configured targets:"
    if [[ "$WITH_TESTS" == true ]]; then echo "  - tests"; fi
    if [[ "$WITH_EXAMPLES" == true ]]; then echo "  - examples"; fi
else
    echo "Note: No examples/tests in this configure. For Xcode: $0 -xcode-only -t $BUILD_TYPE -clean"
fi
