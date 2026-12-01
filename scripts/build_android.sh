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

# VneLogging Android Build Script
#
# Library-focused NDK build (no Gradle/APK scaffolding). Discovers the NDK,
# configures with android.toolchain.cmake, and builds static or shared libs.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
enable_error_trap

BUILD_TYPE="Debug"
ACTION="configure_and_build"
LIB_TYPE="static"
JOBS=10
CLEAN=false
ABI="arm64-v8a"
API_LEVEL="24"
WITH_DEV=false
WITH_TESTS=false
WITH_EXAMPLES=false
NO_TESTS=false
NO_EXAMPLES=false
LIBRARY_ONLY=false

usage() {
    echo "Usage: $0 [-t Debug|Release|RelWithDebInfo|MinSizeRel] [-a configure|build|configure_and_build] [-abi arm64-v8a|x86_64] [-api 24] [-l static|shared] [-clean] [-j N] [--dev] [--with-tests] [--with-examples] [--no-tests] [--no-examples] [--library-only]"
    echo ""
    echo "Library-only NDK build for VneLogging (no Gradle/APK sample scaffolding)."
    echo ""
    echo "Environment:"
    echo "  ANDROID_NDK_ROOT / ANDROID_NDK_HOME  Android NDK root"
    echo "  ANDROID_HOME / ANDROID_SDK_ROOT      Android SDK root (used to find NDK)"
    echo ""
    echo "Examples:"
    echo "  $0 -t Release -abi arm64-v8a -api 24"
    echo "  $0 -t Debug -abi x86_64 -l shared --with-tests"
    echo "  $0 -a configure -l static -clean"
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
        -abi | --abi) require_value "$1" "${2:-}"; ABI="$2"; shift 2 ;;
        -api | --api) require_value "$1" "${2:-}"; API_LEVEL="$2"; shift 2 ;;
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

resolve_tests_and_examples "$LIBRARY_ONLY" "$WITH_DEV" false "$NO_TESTS" "$NO_EXAMPLES"
validate_lib_type "$LIB_TYPE"

if [[ "$ABI" != arm64-v8a && "$ABI" != x86_64 ]]; then
    die "unsupported ABI '$ABI' (expected arm64-v8a or x86_64)"
fi

#------------------------------------------------------------------------------
# Toolchain discovery
#------------------------------------------------------------------------------
resolve_sdk_root() {
    if [[ -n "${ANDROID_HOME:-}" ]]; then echo "$ANDROID_HOME"; return 0; fi
    if [[ -n "${ANDROID_SDK_ROOT:-}" ]]; then echo "$ANDROID_SDK_ROOT"; return 0; fi
    if [[ -d "$HOME/Android/Sdk" ]]; then echo "$HOME/Android/Sdk"; return 0; fi
    if [[ -d "$HOME/Library/Android/sdk" ]]; then echo "$HOME/Library/Android/sdk"; return 0; fi
    return 1
}

resolve_ndk_root() {
    local root
    for root in "${ANDROID_NDK_ROOT:-}" "${ANDROID_NDK_HOME:-}"; do
        if [[ -n "$root" && -f "${root}/build/cmake/android.toolchain.cmake" ]]; then
            echo "$root"
            return 0
        fi
    done
    local sdk_root latest_ndk
    sdk_root="$(resolve_sdk_root || true)"
    if [[ -n "$sdk_root" ]]; then
        latest_ndk="$(ls -1d "${sdk_root}/ndk/"* 2>/dev/null | sort -V | tail -n 1 || true)"
        if [[ -n "$latest_ndk" && -f "${latest_ndk}/build/cmake/android.toolchain.cmake" ]]; then
            echo "$latest_ndk"
            return 0
        fi
    fi
    return 1
}

SDK_ROOT="$(resolve_sdk_root || true)"
NDK_ROOT="$(resolve_ndk_root || true)"

if [[ -z "$NDK_ROOT" ]]; then
    log_error "Android NDK not found."
    cat >&2 <<EOF

Your SDK root is: ${SDK_ROOT:-not found}

Install the NDK, then export:
  export ANDROID_HOME=\$HOME/Android/Sdk   # or \$HOME/Library/Android/sdk on macOS
  export ANDROID_NDK_ROOT=\$ANDROID_HOME/ndk/<version>

EOF
    exit 1
fi

#------------------------------------------------------------------------------
# Paths
#------------------------------------------------------------------------------
NDK_VERSION="$(basename "$NDK_ROOT")"
BUILD_DIR="$PROJECT_ROOT/build/${LIB_TYPE}/${BUILD_TYPE}/build-android-ndk-${NDK_VERSION}-${ABI}"
TOOLCHAIN_FILE="${NDK_ROOT}/build/cmake/android.toolchain.cmake"

CMAKE_ARGS=(
    "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}"
    "-DANDROID_ABI=${ABI}"
    "-DANDROID_PLATFORM=android-${API_LEVEL}"
    "-DANDROID_STL=c++_shared"
    "-DCMAKE_BUILD_TYPE=${BUILD_TYPE}"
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
echo "=== VneLogging Android Build Script ==="
print_kv "Platform" "Android"
print_kv "Build type" "$BUILD_TYPE"
print_kv "Lib type" "$LIB_TYPE"
print_kv "ABI" "$ABI"
print_kv "API level" "$API_LEVEL"
print_kv "Action" "$ACTION"
print_kv "Tests" "$WITH_TESTS"
print_kv "Examples" "$WITH_EXAMPLES"
print_kv "NDK" "$NDK_ROOT"
print_kv "SDK" "${SDK_ROOT:-n/a}"
print_kv "Build dir" "$BUILD_DIR"
print_kv "Jobs" "$JOBS"
echo ""

if [[ "$CLEAN" == true ]]; then
    clean_dirs "$BUILD_DIR"
fi

case "$ACTION" in
    configure)
        cmake_configure "$BUILD_DIR" "" "${CMAKE_ARGS[@]}"
        ;;
    build | configure_and_build)
        cmake_configure "$BUILD_DIR" "" "${CMAKE_ARGS[@]}"
        cmake_build "$BUILD_DIR"
        ;;
    *)
        log_error "unknown action '$ACTION'"
        usage
        ;;
esac

print_success_banner
echo "Build artifacts in: $BUILD_DIR"
