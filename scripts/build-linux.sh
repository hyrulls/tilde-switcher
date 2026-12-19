#!/usr/bin/env bash
# Build, test and package Virtual ATEM Studio on Linux (Ubuntu 24.04 / Linux Mint 22 baseline).
# Produces: virtual-atem-studio_<ver>_amd64.deb, VirtualATEMStudio-x86_64.AppImage, SHA256SUMS
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD:-$ROOT/build-release}"
OUT="${OUT:-$ROOT/dist}"
mkdir -p "$OUT"

cmake -S "$ROOT" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$BUILD" -j"$(nproc)"
(cd "$BUILD" && ctest --output-on-failure)

# Smoke test: start headless, switch, record 4 s, verify a playable file appears.
QT_QPA_PLATFORM=offscreen "$BUILD/virtual-atem-studio" --profile basic --selftest 7 --selftest-record \
  | tee "$OUT/selftest.json"

(cd "$BUILD" && rm -f ./*.deb && cpack -G DEB && cp ./*.deb "$OUT/")

if [[ "${SKIP_APPIMAGE:-0}" != "1" ]]; then
  # Official AppImage type-2 runtime: appended to the image, not executed during the build.
  RT="$BUILD/runtime-x86_64"
  [[ -f "$RT" ]] || curl -fsSL -o "$RT" https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64
  "$ROOT/packaging/linux/appimage/build-appimage-offline.sh" "$BUILD" "$OUT" "$RT"
  # (Alternative with linuxdeploy: packaging/linux/appimage/build-appimage.sh)
fi

"$ROOT/scripts/release-manifest.sh" "$OUT"
echo "Artifacts in $OUT"
