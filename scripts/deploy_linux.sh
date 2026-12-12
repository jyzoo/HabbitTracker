#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build/deploy-linux"
OUT_DIR="${ROOT}/dist/linux"
cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --parallel
mkdir -p "$OUT_DIR"
cp "$BUILD_DIR/HabitTracker" "$OUT_DIR/"

if command -v linuxdeployqt >/dev/null 2>&1; then
  linuxdeployqt "$OUT_DIR/HabitTracker" -appimage
elif command -v linuxdeploy >/dev/null 2>&1; then
  linuxdeploy --appdir "$OUT_DIR/AppDir" --executable "$OUT_DIR/HabitTracker" --plugin qt
else
  echo "Install linuxdeployqt (AppImage) or linuxdeploy with the Qt plugin." >&2
  exit 2
fi
echo "Linux deploy prepared under $OUT_DIR"
