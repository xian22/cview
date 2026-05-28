#!/usr/bin/env bash
# Configure, build, and install cview in one shot.
# Override the install prefix with: PREFIX=/some/path ./configure_make_install.sh
set -euo pipefail

cd "$(dirname "$0")"

PREFIX="${PREFIX:-$HOME/.local}"
BUILD_DIR="${BUILD_DIR:-build}"
BUILD_TYPE="${BUILD_TYPE:-Release}"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

echo "==> Configuring ($BUILD_TYPE) into $BUILD_DIR/"
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

echo "==> Building with $JOBS jobs"
cmake --build "$BUILD_DIR" -j "$JOBS"

echo "==> Installing to $PREFIX"
cmake --install "$BUILD_DIR" --prefix "$PREFIX"

echo
echo "Done. Binary: $PREFIX/bin/cview"
if ! command -v cview >/dev/null 2>&1; then
    echo "Note: 'cview' is not on your PATH. Add this to your shell rc:"
    echo "    export PATH=\"$PREFIX/bin:\$PATH\""
fi
