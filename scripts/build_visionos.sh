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

# VneLogging visionOS Build Script
#
# Builds VneLogging for visionOS (device or simulator) using the Xcode
# CMake generator. Requires Xcode with the xros + xrsimulator SDKs.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

PLATFORM="visionOS"
COMPILER="clang"

BUILD_TYPE="Debug"
ACTION="configure_and_build"
LIB_TYPE="static"
JOBS=10
CLEAN=false
GENERATE_XCODE=false
XCODE_ONLY=false
TARGET="simulator"
DEPLOYMENT_TARGET="1.0"
WITH_DEV=false
WITH_TESTS=false
WITH_EXAMPLES=false
LIBRARY_ONLY=false
NO_TESTS=false
NO_EXAMPLES=false

usage() {
    echo "Usage: $0 [-t <build_type>] [-a <action>] [-l <lib_type>] [-clean] [-j <jobs>] \\"
    echo "          [-xcode] [-xcode-only] [-simulator|-device] [-deployment-target <version>]"
    echo "          [--dev] [--with-tests] [--with-examples] [--library-only]"
    echo ""
    echo "Options:"
    echo "  -t <build_type>    Debug|Release|RelWithDebInfo|MinSizeRel (default: Debug)"
    echo "  -a <action>        configure|build|configure_and_build|test|xcode|xcode_build"
    echo "  -l <lib_type>      static|shared (default: static)"
    echo "  -clean             Clean build and xcode directories first"
    echo "  -j <jobs>          Parallel jobs for xcodebuild (default: 10)"
    echo "  -xcode             Also generate dedicated Xcode project dir"
    echo "  -xcode-only        Only generate dedicated Xcode project dir"
    echo "  -simulator         Build for visionOS simulator (default)"
    echo "  -device            Build for visionOS device"
    echo "  -deployment-target visionOS deployment target (default: 1.0; X.Y)"
    echo "  --dev              Enable tests + examples"
    echo "  --with-tests       Build tests"
    echo "  --with-examples    Build examples"
    echo "  --no-tests         Omit tests (overrides -xcode defaults)"
    echo "  --no-examples      Omit examples"
    echo "  --library-only     Library-only Xcode project"
    echo "  -xcode/-xcode-only enables tests + examples by default"
    echo ""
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
resolve_tests_and_examples "$LIBRARY_ONLY" "$WITH_DEV" "$XCODE_REQUESTED" "$NO_TESTS" "$NO_EXAMPLES"
validate_lib_type "$LIB_TYPE"

#------------------------------------------------------------------------------
# Toolchain and paths
#------------------------------------------------------------------------------
check_xcode_sdks "visionOS" xros xrsimulator
validate_deployment_target "$DEPLOYMENT_TARGET" visionOS "1.0, 1.1, 2.0"
if [[ "$TARGET" == device ]]; then
    SDK="xros"
    show_xcode_sdk_path "visionOS Device SDK" "$SDK"
else
    SDK="xrsimulator"
    show_xcode_sdk_path "visionOS Simulator SDK" "$SDK"
fi

COMPILER_VERSION="$(clang_version)"
echo "$PLATFORM :: $COMPILER-${COMPILER_VERSION}"

BUILD_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/build-visionos-$COMPILER-${COMPILER_VERSION}"
XCODE_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/xcode-visionos-$COMPILER-${COMPILER_VERSION}"

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR" "$XCODE_DIR"
fi

CMAKE_ARGS=(
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_SYSTEM_NAME=visionOS"
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=$DEPLOYMENT_TARGET"
    "-DCMAKE_C_COMPILER=clang"
    "-DCMAKE_CXX_COMPILER=clang++"
    "-DCMAKE_CXX_STANDARD=20"
    "-DCMAKE_CXX_STANDARD_REQUIRED=ON"
    "-DCMAKE_CXX_EXTENSIONS=OFF"
    "-DCMAKE_OSX_SYSROOT=$SDK"
    "-DCMAKE_OSX_ARCHITECTURES=arm64"
)
while IFS= read -r flag; do
    [[ -n "$flag" ]] && CMAKE_ARGS+=("$flag")
done < <(logging_cmake_flags)

#------------------------------------------------------------------------------
# Build
#------------------------------------------------------------------------------
echo "=== VneLogging visionOS Build Script ==="
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE"
print_kv "Target" "$TARGET"
print_kv "Deployment target" "$DEPLOYMENT_TARGET"
print_kv "Action" "$ACTION"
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
        if [[ "$WITH_TESTS" != true ]]; then
            die "Tests are disabled. Reconfigure with --with-tests, --dev, or -xcode without --library-only."
        fi
        cmake_configure "$BUILD_DIR" Xcode "${CMAKE_ARGS[@]}"
        xcode_build "$BUILD_DIR" "$(xcode_configuration "$BUILD_TYPE")" "$SDK"
        run_ctest "$BUILD_DIR" -C "$BUILD_TYPE"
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
echo "Target: $TARGET (visionOS $DEPLOYMENT_TARGET)"
