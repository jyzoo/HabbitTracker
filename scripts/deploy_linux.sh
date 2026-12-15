#!/usr/bin/env bash
set -euo pipefail

if [[ "$(uname -s)" != Linux ]]; then
  echo "Run this script on Linux; a Windows host cannot produce or verify the Linux package." >&2
  exit 2
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build/deploy-linux"
OUT_DIR="${ROOT}/dist/linux"
APPDIR="${OUT_DIR}/AppDir"

if ! command -v linuxdeploy >/dev/null 2>&1 && ! command -v linuxdeployqt >/dev/null 2>&1; then
  echo "Install linuxdeploy with the Qt plugin or linuxdeployqt before packaging." >&2
  exit 2
fi

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build "${BUILD_DIR}" --parallel
mkdir -p "${OUT_DIR}" "${APPDIR}/usr/bin"
pushd "${OUT_DIR}" >/dev/null

if command -v linuxdeploy >/dev/null 2>&1; then
  linuxdeploy --appdir "${APPDIR}" --executable "${BUILD_DIR}/HabitTracker" --plugin qt
  if command -v linuxdeploy-plugin-appimage >/dev/null 2>&1; then
    linuxdeploy --appdir "${APPDIR}" --output appimage
  else
    echo "linuxdeploy-plugin-appimage not found; AppDir will be prepared without AppImage." >&2
  fi
else
  cp "${BUILD_DIR}/HabitTracker" "${APPDIR}/usr/bin/HabitTracker"
  cat > "${APPDIR}/HabitTracker.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=HabitTracker
Exec=HabitTracker
Categories=Office;
DESKTOP
  linuxdeployqt "${APPDIR}/usr/bin/HabitTracker" -appimage -extra-plugins=sqldrivers/libqsqlite.so
fi
popd >/dev/null

SQLITE_PLUGIN="$(find "${APPDIR}" -type f \( -name libqsqlite.so -o -name qsqlite.so \) -print -quit)"
if [[ -z "${SQLITE_PLUGIN}" ]]; then
  echo "The packaged Qt plugins do not contain the SQLite QSQLITE driver." >&2
  exit 3
fi

cat > "${OUT_DIR}/run-habittracker.sh" <<'RUNNER'
#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -x "${ROOT}/AppDir/usr/bin/HabitTracker" ]]; then
  exec "${ROOT}/AppDir/usr/bin/HabitTracker" "$@"
fi
APPIMAGE="$(find "${ROOT}" -maxdepth 1 -type f -name '*.AppImage' -print -quit)"
if [[ -n "${APPIMAGE}" ]]; then
  exec "${APPIMAGE}" "$@"
fi
echo "No bundled HabitTracker executable or AppImage found." >&2
exit 2
RUNNER
chmod +x "${OUT_DIR}/run-habittracker.sh"
echo "Linux package prepared under ${OUT_DIR}; launch it with run-habittracker.sh."
