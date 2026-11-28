#!/usr/bin/env bash

#==============================================================================
# Copyright (c) 2026 Ajeet Singh Yadav. All rights reserved.
# Licensed under the Apache License, Version 2.0 (the "License")
#
# Author: Ajeet Singh Yadav
# Created: November 2026
#==============================================================================

# VneLogging Documentation Generator
#
# Drives Doxygen API docs via CMake (-DENABLE_DOXYGEN=ON --target doc_doxygen)
# and optionally validates links.

set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/../lib/common.sh"
enable_error_trap

DOCS_DIR="$PROJECT_ROOT/docs"
BUILD_DIR="$PROJECT_ROOT/build/docs"
DOXYGEN_HTML="$BUILD_DIR/docs/html"
DOXYGEN_AVAILABLE=false
LINK_CHECK_AVAILABLE=false

show_help() {
    echo "VneLogging Documentation Generator"
    echo ""
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  --help, -h     Show this help message"
    echo "  --api-only     Generate only API documentation (via CMake + Doxygen)"
    echo "  --validate     Only validate existing documentation links and coverage"
    echo ""
    echo "Examples:"
    echo "  $0              # Generate API docs, validate links, coverage report"
    echo "  $0 --api-only   # Generate only API docs"
    echo "  $0 --validate   # Only validate links and coverage"
}

check_prerequisites() {
    log_info "Checking prerequisites..."

    if [[ ! -f "$PROJECT_ROOT/CMakeLists.txt" ]]; then
        die "Not in VneLogging project root. Please run from project root."
    fi
    require_command cmake "CMake not found. Please install CMake."

    if command -v doxygen >/dev/null 2>&1; then
        DOXYGEN_AVAILABLE=true
    else
        log_warn "Doxygen not found. API documentation will not be generated."
    fi
    if command -v markdown-link-check >/dev/null 2>&1; then
        LINK_CHECK_AVAILABLE=true
    else
        log_warn "markdown-link-check not found. Link validation will be skipped."
    fi

    log_ok "Prerequisites check completed"
}

generate_api_docs() {
    if [[ "$DOXYGEN_AVAILABLE" != true ]]; then
        log_warn "Skipping API documentation generation (Doxygen not available)"
        return 0
    fi

    log_info "Generating API documentation (via CMake)..."
    cmake -S "$PROJECT_ROOT" -B "$BUILD_DIR" \
        -DENABLE_DOXYGEN=ON \
        -DVNE_LOGGING_DEV=OFF \
        -DVNE_LOGGING_LIB_TYPE=static \
        -DBUILD_TESTS=OFF \
        -DVNE_LOGGING_TESTS=OFF \
        -DBUILD_EXAMPLES=OFF
    cmake --build "$BUILD_DIR" --target doc_doxygen

    if [[ -f "$DOXYGEN_HTML/index.html" ]]; then
        log_ok "API documentation generated successfully"
        log_info "API documentation available at: $DOXYGEN_HTML/index.html"
    else
        log_warn "API documentation may have failed (expected at $DOXYGEN_HTML/index.html)"
    fi
}

check_links() {
    log_info "Checking links in: ${1#"$PROJECT_ROOT"/}"
    markdown-link-check "$1" 2>/dev/null
}

validate_links() {
    if [[ "$LINK_CHECK_AVAILABLE" != true ]]; then
        log_warn "Skipping link validation (markdown-link-check not available)"
        return 0
    fi

    log_info "Validating documentation links..."
    local failed_links=0 file
    if [[ -d "$DOCS_DIR" ]]; then
        while IFS= read -r -d '' file; do
            if ! check_links "$file"; then
                failed_links=$((failed_links + 1))
            fi
        done < <(find "$DOCS_DIR" -name "*.md" -print0 2>/dev/null || true)
    fi
    if [[ -f "$PROJECT_ROOT/README.md" ]] && ! check_links "$PROJECT_ROOT/README.md"; then
        failed_links=$((failed_links + 1))
    fi

    if [[ $failed_links -eq 0 ]]; then
        log_ok "All documentation links are valid"
    else
        log_error "Found $failed_links files with broken links"
        return 1
    fi
}

generate_coverage_report() {
    log_info "Generating documentation coverage report..."

    local total_files=0 documented_files=0 dir file
    for dir in "$PROJECT_ROOT/include" "$PROJECT_ROOT/src"; do
        if [[ ! -d "$dir" ]]; then continue; fi
        while IFS= read -r -d '' file; do
            total_files=$((total_files + 1))
            if grep -q "@brief\|@class\|@function\|@param\|@file" "$file" 2>/dev/null; then
                documented_files=$((documented_files + 1))
            fi
        done < <(find "$dir" \( -name "*.h" -o -name "*.hpp" -o -name "*.cpp" \) -print0 2>/dev/null || true)
    done

    if [[ $total_files -eq 0 ]]; then
        log_warn "No source files found to analyze"
        return 0
    fi
    local coverage=$((documented_files * 100 / total_files))
    log_info "Documentation Coverage: $documented_files/$total_files files ($coverage%)"
    if [[ $coverage -lt 80 ]]; then
        log_warn "Documentation coverage is below 80%"
    else
        log_ok "Documentation coverage is acceptable"
    fi
}

case "${1:-}" in
    --help | -h)
        show_help
        ;;
    --api-only)
        check_prerequisites
        generate_api_docs
        ;;
    --validate)
        check_prerequisites
        validate_links
        generate_coverage_report
        ;;
    "")
        log_info "Starting VneLogging documentation generation..."
        check_prerequisites
        generate_api_docs
        if [[ -d "$DOCS_DIR" ]]; then
            validate_links
        fi
        generate_coverage_report
        log_ok "Documentation generation completed successfully!"
        ;;
    *)
        log_error "Unknown option: $1"
        show_help
        exit 1
        ;;
esac
