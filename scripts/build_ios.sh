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

# VneLogging iOS Build Script
#
# Builds VneLogging for iOS devices and simulator using the Xcode CMake generator.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

PLATFORM="iOS"
COMPILER="clang"

BUILD_TYPE="Debug"
ACTION="configure_and_build"
LIB_TYPE="static"
JOBS=10
CLEAN=false
GENERATE_XCODE=false
XCODE_ONLY=false
TARGET="simulator"
DEPLOYMENT_TARGET="15.0"
WITH_DEV=false
WITH_TESTS=false
WITH_EXAMPLES=false
LIBRARY_ONLY=false
NO_TESTS=false
NO_EXAMPLES=false

usage() {
    echo "Usage: $0 [-t <build_type>] [-a <action>] [-l <lib_type>] [-clean] [-j <jobs>] [-xcode] [-xcode-only] [-simulator] [-device] [-deployment-target <version>] [--dev] [--with-tests] [--with-examples] [--library-only]"
    echo "Options:"
    echo "  -t <build_type>    Debug|Release|RelWithDebInfo|MinSizeRel"
    echo "  -a <action>        configure|build|configure_and_build|test|xcode|xcode_build"
    echo "  -l <lib_type>      static|shared (default: static). Build dir: build/<lib_type>/..."
    echo "  -clean             Clean build and xcode directories first"
    echo "  -j <jobs>          Number of parallel jobs (default: 10)"
    echo "  -xcode             Also generate dedicated Xcode project dir"
    echo "  -xcode-only        Only generate dedicated Xcode project dir"
    echo "  -simulator         Build for iOS Simulator (default)"
    echo "  -device            Build for iOS Device"
    echo "  -deployment-target iOS deployment target (default: 15.0)"
    echo "  --dev              Enable examples (tests rejected on iOS; use with --no-tests)"
    echo "  --with-tests       Rejected: runnable tests are unsupported on iOS"
    echo "  --with-examples    Build examples"
    echo "  --no-tests         Omit tests (default for iOS; use with --dev)"
    echo "  --no-examples      Omit examples (overrides -xcode defaults)"
    echo "  --library-only     Library-only Xcode project (no tests or examples)"
    echo ""
    echo "Note: Runnable tests are unsupported on iOS (suite disabled in tests/CMakeLists.txt)."
    echo "      --with-tests, --dev without --no-tests, and -a test are rejected."
    echo ""
    echo "Examples:"
    echo "  $0 -xcode-only -t Debug"
    echo "  $0 -t Debug -a configure_and_build --with-examples"
    echo "  $0 -t Release -l static -device -j 8"
    exit 1
}

#------------------------------------------------------------------------------
# Options
#------------------------------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case "$1" in
        -t | --type | --build-type) require_value "$1" "${2:-}"; BUILD_TYPE="$2"; shift 2 ;;
        -a | --action) require_value "$1" "${2:-}"; ACTION="$2"; shift 2 ;;
        -l | --lib-type) require_value "$1" "${2:-}"; LIB_TYPE="$2"; shift 2 ;;
        -j | --jobs) require_value "$1" "${2:-}"; set_jobs "$2"; shift 2 ;;
        -j*) set_jobs "${1#-j}"; shift ;;
        -clean | --clean) CLEAN=true; shift ;;
        -xcode | --xcode) GENERATE_XCODE=true; shift ;;
        -xcode-only | --xcode-only) XCODE_ONLY=true; ACTION="xcode"; shift ;;
        -simulator | --simulator) TARGET="simulator"; shift ;;
        -device | --device) TARGET="device"; shift ;;
        -deployment-target | --deployment-target) require_value "$1" "${2:-}"; DEPLOYMENT_TARGET="$2"; shift 2 ;;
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

XCODE_REQUESTED=false
if [[ "$GENERATE_XCODE" == true || "$XCODE_ONLY" == true || "$ACTION" == xcode ]]; then
    XCODE_REQUESTED=true
fi
# Pass ide_project=false so -xcode does not enable tests; suite is disabled for iOS in
# tests/CMakeLists.txt. Still turn examples on for IDE workflows unless opted out.
resolve_tests_and_examples "$LIBRARY_ONLY" "$WITH_DEV" false "$NO_TESTS" "$NO_EXAMPLES"
if [[ "$XCODE_REQUESTED" == true && "$LIBRARY_ONLY" != true && "$NO_EXAMPLES" != true ]]; then
    WITH_EXAMPLES=true
fi
if [[ "$WITH_TESTS" == true ]]; then
    die "Runnable tests are not registered for iOS (tests/CMakeLists.txt disables the suite). Omit --with-tests/--dev and do not use -a test."
fi
validate_lib_type "$LIB_TYPE"

#------------------------------------------------------------------------------
# Toolchain and paths
#------------------------------------------------------------------------------
check_xcode_sdks "iOS" iphoneos iphonesimulator
if [[ "$TARGET" == device ]]; then
    SDK="iphoneos"
    show_xcode_sdk_path "iOS Device SDK" "$SDK"
else
    SDK="iphonesimulator"
    show_xcode_sdk_path "iOS Simulator SDK" "$SDK"
fi
validate_deployment_target "$DEPLOYMENT_TARGET" iOS "15.0, 16.0, 17.0, 18.0"
echo "Using iOS deployment target: $DEPLOYMENT_TARGET"

COMPILER_VERSION="$(clang_version)"
echo "$PLATFORM :: $COMPILER-${COMPILER_VERSION}"

BUILD_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/build-ios-$COMPILER-${COMPILER_VERSION}"
XCODE_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/xcode-ios-$COMPILER-${COMPILER_VERSION}"

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR" "$XCODE_DIR"
fi

CMAKE_ARGS=(
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_SYSTEM_NAME=iOS"
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=$DEPLOYMENT_TARGET"
    "-DCMAKE_C_COMPILER=clang"
    "-DCMAKE_CXX_COMPILER=clang++"
    "-DCMAKE_CXX_STANDARD=20"
    "-DCMAKE_CXX_STANDARD_REQUIRED=ON"
    "-DCMAKE_CXX_EXTENSIONS=OFF"
    "-DCMAKE_OSX_SYSROOT=$SDK"
)
if [[ "$TARGET" == device ]]; then
    CMAKE_ARGS+=("-DCMAKE_OSX_ARCHITECTURES=arm64")
else
    CMAKE_ARGS+=("-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64")
fi
while IFS= read -r flag; do
    [[ -n "$flag" ]] && CMAKE_ARGS+=("$flag")
done < <(logging_cmake_flags)

#------------------------------------------------------------------------------
# Build
#------------------------------------------------------------------------------
echo "=== VneLogging iOS Build Script ==="
print_kv "Platform" "$PLATFORM"
print_kv "Compiler" "$COMPILER"
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE"
print_kv "Target" "$TARGET"
print_kv "Deployment target" "$DEPLOYMENT_TARGET"
print_kv "Action" "$ACTION"
print_kv "Generate Xcode" "$GENERATE_XCODE"
print_kv "Tests" "$WITH_TESTS"
print_kv "Examples" "$WITH_EXAMPLES"
print_kv "Jobs" "$JOBS"
echo ""

case "$ACTION" in
    configure)
        cmake_configure "$BUILD_DIR" Xcode "${CMAKE_ARGS[@]}"
        ;;
    build | configure_and_build)
        cmake_configure "$BUILD_DIR" Xcode "${CMAKE_ARGS[@]}"
        xcode_build "$BUILD_DIR" "$(xcode_configuration "$BUILD_TYPE")" "$SDK"
        if [[ "$GENERATE_XCODE" == true ]]; then
            cmake_configure "$XCODE_DIR" Xcode "${CMAKE_ARGS[@]}"
        fi
        ;;
    xcode_build)
        cmake_configure "$BUILD_DIR" Xcode "${CMAKE_ARGS[@]}"
        xcode_build "$BUILD_DIR" "$(xcode_configuration "$BUILD_TYPE")" "$SDK"
        ;;
    xcode | xcode-only)
        cmake_configure "$XCODE_DIR" Xcode "${CMAKE_ARGS[@]}"
        ;;
    test)
        die "Runnable tests are not registered for iOS (tests/CMakeLists.txt disables the suite)."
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
    echo "Xcode project generated in: $BUILD_DIR"
    echo "To open in Xcode: open $BUILD_DIR/*.xcodeproj"
    if [[ "$GENERATE_XCODE" == true ]]; then
        echo "Additional Xcode project in: $XCODE_DIR"
    fi
fi
echo "Build artifacts in: $BUILD_DIR"
echo "Target: $TARGET (iOS $DEPLOYMENT_TARGET)"
