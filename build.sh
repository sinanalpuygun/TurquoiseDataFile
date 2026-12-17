#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="build"
DIST_DIR="dist/tqdf-package"

GENERATOR_ARGS=()
if command -v ninja >/dev/null 2>&1; then
    GENERATOR_ARGS=(-G Ninja)
fi

cmake -B "$BUILD_DIR" "${GENERATOR_ARGS[@]}" -DTQDF_BUILD_TESTS=OFF -DTQDF_MODE=RUN
cmake --build "$BUILD_DIR"
cmake --install "$BUILD_DIR" --prefix "$DIST_DIR"

echo "[BUILD] Complete. Package: $DIST_DIR"