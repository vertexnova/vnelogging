#!/usr/bin/env python3
"""
Clang formatter for C/C++ sources.

C/C++ scope matches CI: src, include, tests, examples.

Usage (from any directory; use ``python3`` so PATH is yours, not the kernel's):
    python3 scripts/clang_formatter.py all --dry-run
    python3 scripts/clang_formatter.py src
    python3 scripts/clang_formatter.py --file path/to/file.cpp

Folder and file arguments are resolved against the current directory first, then the
repository root. ``scripts/format.sh`` wraps the ``all`` form.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

# This file lives in <repo>/scripts/. Moving it deeper changes this index; main() checks
# for .clang-format at the result so a wrong root fails loudly instead of formatting nothing.
PROJECT_ROOT = Path(__file__).resolve().parents[1]

CPP_EXTENSIONS = (
    ".h",
    ".cpp",
    ".cc",
    ".cxx",
    ".c++",
    ".mm",
    ".m",
    ".hpp",
    ".hxx",
    ".h++",
    ".c",
)
CI_DIRS = ("src", "include", "tests", "examples")
EXCLUDE_DIRS = {"build", ".git", "node_modules", "CMakeFiles", "__pycache__", "deps", ".venv", "venv"}

# Files per clang-format process. Keeps the command line well under the Windows limit.
BATCH_SIZE = 100


def find_source_files(folder_path: Path, extensions: tuple[str, ...] = CPP_EXTENSIONS) -> list[str]:
    """Find source files with the given extensions recursively under folder_path."""
    source_files = []
    for root, dirs, files in os.walk(Path(folder_path).resolve(), topdown=True):
        dirs[:] = [d for d in dirs if d not in EXCLUDE_DIRS]
        for f in files:
            if f.lower().endswith(extensions):
                source_files.append(str(Path(root) / f))
    return source_files


def is_source_file(file_path: Path) -> bool:
    return file_path.suffix.lower() in CPP_EXTENSIONS


def resolve_user_path(arg: str) -> Path:
    """Resolve a path the user typed: as given (cwd-relative or absolute), else under the repo root."""
    as_given = Path(arg)
    if as_given.exists():
        return as_given.resolve()
    return (PROJECT_ROOT / arg).resolve()


def get_clang_format_binary() -> str | None:
    """Prefer CI's LLVM clang-format 17; avoid Apple clang-format mismatches on macOS."""
    candidates = [
        "clang-format-17",
        # Homebrew kegs, present even when not linked as clang-format-17 on PATH.
        "/opt/homebrew/opt/llvm@17/bin/clang-format",
        "/usr/local/opt/llvm@17/bin/clang-format",
        "/home/linuxbrew/.linuxbrew/opt/llvm@17/bin/clang-format",
        "clang-format",
    ]
    for candidate in candidates:
        try:
            result = subprocess.run([candidate, "--version"], capture_output=True, text=True, check=True)
        except (subprocess.CalledProcessError, FileNotFoundError):
            continue
        version = (result.stdout or "") + (result.stderr or "")
        # Apple clang-format shares a major version with CI but formats differently.
        if candidate == "clang-format" and "Apple clang-format" in version:
            continue
        return candidate
    # Last resort: any clang-format at all, Apple's included, with a warning from main().
    try:
        subprocess.run(["clang-format", "--version"], capture_output=True, check=True)
        return "clang-format"
    except (subprocess.CalledProcessError, FileNotFoundError):
        return None


def batches(items: list[str], size: int):
    for start in range(0, len(items), size):
        yield items[start : start + size]


def run_clang_format(binary: str, files: list[str], dry_run: bool, verbose: bool) -> bool:
    if not files:
        print("No source files found to format.")
        return True

    print(f"Found {len(files)} source files ({'check' if dry_run else 'format in place'}, using {binary}).")
    base_cmd = [binary, "--style=file", "--fallback-style=Google"]
    mode_args = ["--dry-run", "--Werror"] if dry_run else ["-i"]

    ok = True
    for chunk in batches(files, BATCH_SIZE):
        if verbose:
            for f in chunk:
                print(f"  {f}")
        result = subprocess.run(base_cmd + mode_args + chunk, capture_output=True, text=True)
        if result.returncode != 0:
            ok = False
            if result.stderr:
                print(result.stderr, file=sys.stderr, end="" if result.stderr.endswith("\n") else "\n")

    if dry_run:
        if ok:
            print("All files are formatted correctly.")
        else:
            print("One or more files need formatting. Run ./scripts/format.sh to fix them.")
    elif not ok:
        print("clang-format reported errors (see above).", file=sys.stderr)
    return ok


def main():
    parser = argparse.ArgumentParser(
        description="Format C/C++ using clang-format (matches CI when using clang-format-17)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )

    parser.add_argument(
        "folder_positional",
        nargs="?",
        default=None,
        metavar="FOLDER_OR_ALL",
        help='Folder to format recursively, or "all" for CI dirs (src, include, tests, examples). '
        "Alternative to --folder / --file.",
    )
    parser.add_argument(
        "--folder",
        "-f",
        dest="folder_option",
        metavar="PATH",
        nargs="?",
        const="all",
        default=None,
        help="Same as positional folder; omit PATH after --folder to use CI dirs (same as 'all').",
    )
    parser.add_argument("--file", metavar="PATH", default=None, help="Format a single file")

    parser.add_argument("--dry-run", action="store_true", help="Check only (CI-style); exit 1 on violations")
    parser.add_argument("--verbose", action="store_true", help="List every file")

    args = parser.parse_args()

    if args.file is not None:
        if args.folder_positional is not None or args.folder_option is not None:
            parser.error("Do not combine --file with a folder argument or --folder.")
    elif args.folder_positional is not None and args.folder_option is not None:
        parser.error("Use either positional FOLDER_OR_ALL or --folder, not both.")
    elif args.folder_positional is None and args.folder_option is None:
        parser.error(
            "Specify a folder (e.g. all or src), use --folder, or use --file PATH. "
            "Example: python3 scripts/clang_formatter.py all --dry-run"
        )

    style_file = PROJECT_ROOT / ".clang-format"
    if not style_file.is_file():
        print(f"Error: {style_file} not found; this script must live in <repo>/scripts/.", file=sys.stderr)
        sys.exit(1)

    print("Clang Formatter")
    print("=" * 40)
    print(f"Style file: {style_file}")
    print()

    if args.file:
        target_file = resolve_user_path(args.file)
        if not target_file.is_file():
            print(f"Error: File not found: {args.file}", file=sys.stderr)
            sys.exit(1)
        if not is_source_file(target_file):
            print(f"Error: {target_file} is not a supported source file type.", file=sys.stderr)
            sys.exit(1)
        source_files = [str(target_file)]
    else:
        folder_arg = args.folder_option if args.folder_option is not None else args.folder_positional
        if folder_arg.lower() in ("all", "ci"):
            source_files = []
            for d in CI_DIRS:
                p = PROJECT_ROOT / d
                if p.is_dir():
                    source_files.extend(find_source_files(p))
            source_files = sorted(set(source_files))
            print(f"Target: CI dirs - {len(source_files)} files ({', '.join(CI_DIRS)})")
            # An empty "all" means the root or the layout is wrong; never let CI pass on nothing.
            if not source_files:
                print(f"Error: no source files under {PROJECT_ROOT} ({', '.join(CI_DIRS)}).", file=sys.stderr)
                sys.exit(1)
        else:
            target_folder = resolve_user_path(folder_arg)
            if not target_folder.is_dir():
                print(f"Error: Target folder not found: {folder_arg}", file=sys.stderr)
                sys.exit(1)
            print(f"Target folder (recursive): {target_folder}")
            source_files = sorted(set(find_source_files(target_folder)))
        print()

    binary = get_clang_format_binary()
    if binary is None:
        print("Error: clang-format not found.", file=sys.stderr)
        print("  Ubuntu/Debian: sudo apt install clang-format-17", file=sys.stderr)
        print("  macOS (Homebrew): brew install llvm@17", file=sys.stderr)
        sys.exit(1)
    # Absolute Homebrew paths and clang-format-17 are CI-compatible; a plain name may not be.
    if binary == "clang-format-17" or "llvm@17" in binary:
        print(f"Using CI-compatible formatter: {binary}")
    else:
        print(
            f"Note: Using '{binary}'. CI uses LLVM clang-format 17 "
            "(brew install llvm@17, or sudo apt install clang-format-17)."
        )

    if run_clang_format(binary, source_files, args.dry_run, args.verbose):
        print("\nFormatting completed successfully.")
    else:
        print("\nFormatting failed.")
        sys.exit(1)


if __name__ == "__main__":
    main()
