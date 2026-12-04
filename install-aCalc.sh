#!/usr/bin/env bash

set -Eeuo pipefail

# Resolve the source file relative to this script, not the current directory.
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
SOURCE_FILE="$SCRIPT_DIR/acalc.c"

if ! command -v pkg >/dev/null 2>&1 || [[ -z "${PREFIX:-}" ]]; then
    echo "Error: This installer must be run inside Termux." >&2
    exit 1
fi

if [[ ! -f "$SOURCE_FILE" ]]; then
    echo "Error: Source file not found: $SOURCE_FILE" >&2
    echo "Make sure acalc.c is in the same directory as this installer." >&2
    exit 1
fi

echo "Installing aCalc..."
pkg install clang -y

INSTALL_DIR="$PREFIX/bin"
mkdir -p "$INSTALL_DIR"
TEMP_FILE="$(mktemp "$INSTALL_DIR/.acalc.XXXXXX")"
trap 'rm -f "$TEMP_FILE"' EXIT

clang -std=c11 -Wall -Wextra -Wpedantic "$SOURCE_FILE" -o "$TEMP_FILE" -lm
chmod 755 "$TEMP_FILE"
mv -f "$TEMP_FILE" "$INSTALL_DIR/acalc"

trap - EXIT
echo "Installation successful."
echo "Try: acalc help"
