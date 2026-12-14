#!/usr/bin/env bash
set -euo pipefail

MODE="${1:-RUN}"
BUILD_DIR="build"
DIST_DIR="dist/tqdf-package"

case "$MODE" in
  TEST|DEV|RUN|test|dev|run)
    MODE_UPPER="$(printf '%s' "$MODE" | tr '[:lower:]' '[:upper:]')"
    ;;
  *)
    echo "[BUILD] Invalid mode: $MODE (Available: TEST, DEV, RUN)" >&2
    exit 1
    ;;
esac

GENERATOR_ARGS=()
if command -v ninja >/dev/null 2>&1; then
  GENERATOR_ARGS=(-G Ninja)
fi

echo "[BUILD] Mod: $MODE_UPPER"
cmake -B "$BUILD_DIR" "${GENERATOR_ARGS[@]}" -DTQDF_MODE="$MODE_UPPER"
cmake --build "$BUILD_DIR"
cmake --install "$BUILD_DIR" --prefix "$DIST_DIR"

echo "[BUILD] Complete. Paket: $DIST_DIR"