#!/usr/bin/env bash
set -euo pipefail

OS_RAW="$(uname -s)"
ARCH_RAW="$(uname -m)"

case "$OS_RAW" in
    Linux*)  OS_NAME="linux" ;;
    Darwin*) OS_NAME="macos" ;;
    MINGW*|MSYS*|CYGWIN*) OS_NAME="windows" ;;
    *)       OS_NAME="$(printf '%s' "$OS_RAW" | tr '[:upper:]' '[:lower:]')" ;;
esac

case "$ARCH_RAW" in
    x86_64|amd64)  ARCH_NAME="x64" ;;
    aarch64|arm64) ARCH_NAME="arm64" ;;
    *)             ARCH_NAME="$(printf '%s' "$ARCH_RAW" | tr '[:upper:]' '[:lower:]')" ;;
esac

TARGET_TAG="${OS_NAME}-${ARCH_NAME}"
BUILD_DIR="build-${TARGET_TAG}"
DIST_DIR="dist/tqdf-package-${TARGET_TAG}"

GENERATOR_ARGS=()
if command -v ninja >/dev/null 2>&1; then
    GENERATOR_ARGS=(-G Ninja)
fi

rm -rf "$DIST_DIR"

cmake -B "$BUILD_DIR" "${GENERATOR_ARGS[@]}" \
    -DTQDF_BUILD_TESTS=OFF \
    -DTQDF_BUILD_SHARED=OFF \
    -DTQDF_ENABLE_INSTALL=ON \
    -DTQDF_MODE=RUN

cmake --build "$BUILD_DIR"
cmake --install "$BUILD_DIR" --prefix "$DIST_DIR"

echo "[BUILD] Complete. Build: $BUILD_DIR | Package: $DIST_DIR"