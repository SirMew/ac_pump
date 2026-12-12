#!/usr/bin/env bash
# Usage: ./build.sh [build|flash|clean]   (default: build)
# Env:   PORT=/dev/ttyUSB0 ./build.sh flash
#        BAUD=57600 ./build.sh flash       (old-bootloader Nano clones)
set -euo pipefail
cd "$(dirname "$0")"

BUILD_DIR=build
PORT="${PORT:-}"
BAUD="${BAUD:-115200}"
CMD="${1:-build}"

need() { command -v "$1" >/dev/null || { echo "error: '$1' not found - see README for install" >&2; exit 1; }; }

detect_port() {
    [[ -n "$PORT" ]] && return
    for p in /dev/ttyACM0 /dev/ttyUSB0; do
        [[ -e "$p" ]] && { PORT="$p"; return; }
    done
    echo "error: no serial port found. Plug in the board or set PORT=..." >&2
    exit 1
}

configure() {
    cmake -S . -B "$BUILD_DIR" \
        -DCMAKE_TOOLCHAIN_FILE=cmake/avr-gcc.cmake \
        -DCMAKE_BUILD_TYPE=Release \
        -DAVRDUDE_PORT="${PORT:-/dev/ttyACM0}" \
        -DAVRDUDE_BAUD="$BAUD"
}

case "$CMD" in
    build)
        need avr-gcc; need cmake
        configure
        cmake --build "$BUILD_DIR"
        ;;
    flash)
        need avr-gcc; need cmake; need avrdude
        detect_port
        [[ -w "$PORT" ]] || echo "warning: no write access to $PORT (add yourself to the 'dialout' group)" >&2
        configure
        cmake --build "$BUILD_DIR" --target flash
        ;;
    clean)
        rm -rf "$BUILD_DIR"
        echo "cleaned"
        ;;
    *)
        echo "usage: $0 [build|flash|clean]" >&2
        exit 2
        ;;
esac
