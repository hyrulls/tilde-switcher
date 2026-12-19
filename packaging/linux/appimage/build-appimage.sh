#!/usr/bin/env bash
# AppImage (white paper 11.3) using linuxdeploy + the Qt and GStreamer plugins.
# Usage: build-appimage.sh <cmake-build-dir> <output-dir>
set -euo pipefail
BUILD="$1"; OUT="$2"
ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
TOOLS="${TOOLS:-$BUILD/appimage-tools}"
APPDIR="$BUILD/AppDir"
mkdir -p "$TOOLS"
fetch() { [[ -x "$TOOLS/$1" ]] || { curl -fsSL -o "$TOOLS/$1" "$2"; chmod +x "$TOOLS/$1"; }; }
fetch linuxdeploy-x86_64.AppImage https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
fetch linuxdeploy-plugin-qt-x86_64.AppImage https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage
fetch linuxdeploy-plugin-gstreamer.sh https://raw.githubusercontent.com/linuxdeploy/linuxdeploy-plugin-gstreamer/master/linuxdeploy-plugin-gstreamer.sh

rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$BUILD" --prefix /usr

export PATH="$TOOLS:$PATH"
export QML_SOURCES_PATHS="$ROOT/ui"
export EXTRA_QT_PLUGINS="sqldrivers"
export EXTRA_PLATFORM_PLUGINS="libqwayland-egl.so;libqwayland-generic.so"
export APPIMAGE_EXTRACT_AND_RUN=1
export LDAI_OUTPUT="$OUT/VirtualATEMStudio-x86_64.AppImage"
export LDAI_UPDATE_INFORMATION="gh-releases-zsync|virtual-atem-studio|virtual-atem-studio|latest|VirtualATEMStudio-*x86_64.AppImage.zsync"

"$TOOLS/linuxdeploy-x86_64.AppImage" --appdir "$APPDIR" \
  --desktop-file "$APPDIR/usr/share/applications/virtual-atem-studio.desktop" \
  --icon-file "$ROOT/resources/icons/virtual-atem-studio.png" --icon-filename virtual-atem-studio \
  --plugin qt --plugin gstreamer --output appimage
echo "AppImage: $LDAI_OUTPUT"
