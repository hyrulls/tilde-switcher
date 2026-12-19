#!/usr/bin/env bash
# AppImage without linuxdeploy (white paper 11.3).
# Bundles the app with the Qt, QML and GStreamer files of the build machine, then
# packs a squashfs image behind the official AppImage type-2 runtime.
#
# Usage: build-appimage-offline.sh <cmake-build-dir> <output-dir> <runtime-x86_64>
#   runtime-x86_64: https://github.com/AppImage/type2-runtime/releases (only appended, never run here)
# Base system: Ubuntu 24.04 / Linux Mint 22 (glibc 2.39) — the AppImage runs on that glibc or newer.
set -euo pipefail
BUILD="$1"; OUT="$2"; RUNTIME="$3"
ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
APPDIR="$BUILD/AppDir"
ARCHLIB=/usr/lib/x86_64-linux-gnu
QTDIR=$ARCHLIB/qt6
LIB="$APPDIR/usr/lib"

rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$BUILD" --prefix /usr >/dev/null
mkdir -p "$LIB" "$APPDIR/usr/plugins" "$APPDIR/usr/qml" "$LIB/gstreamer-1.0" "$APPDIR/usr/libexec"

# ---- Qt plugins -----------------------------------------------------------
for d in platforms platforminputcontexts xcbglintegrations wayland-decoration-client wayland-graphics-integration-client \
         wayland-shell-integration imageformats iconengines sqldrivers tls generic; do
  [[ -d "$QTDIR/plugins/$d" ]] && cp -a "$QTDIR/plugins/$d" "$APPDIR/usr/plugins/"
done
rm -f "$APPDIR"/usr/plugins/sqldrivers/libqsql{mysql,psql,odbc,ibase}*.so

# ---- QML modules used by the UI -------------------------------------------
copyqml() { mkdir -p "$APPDIR/usr/qml/$(dirname "$1")"; cp -a "$QTDIR/qml/$1" "$APPDIR/usr/qml/$1"; }
for m in QtQml QtCore QtQuick/Controls QtQuick/Templates QtQuick/Layouts QtQuick/Window QtQuick/Dialogs \
         QtQuick/Shapes QtQuick/tooling Qt/labs/folderlistmodel; do
  [[ -e "$QTDIR/qml/$m" ]] && copyqml "$m"
done
find "$QTDIR/qml/QtQuick" -maxdepth 1 -type f -exec cp -a {} "$APPDIR/usr/qml/QtQuick/" \;
# Only the Basic style is used (QQuickStyle::setStyle("Basic")).
for s in Fusion Imagine Material Universal FluentWinUI3 Windows macOS iOS; do rm -rf "$APPDIR/usr/qml/QtQuick/Controls/$s"; done

# ---- GStreamer plugins used by the engines --------------------------------
GSTSRC=$ARCHLIB/gstreamer-1.0
for p in coreelements app videoconvertscale videoconvert videoscale videorate videotestsrc pango audioconvert audioresample \
         audiotestsrc audiomixer volume level equalizer audiofx matroska isomp4 flv mpegtsmux rtmp2 srt \
         videoparsersbad audioparsers openh264 libav playback typefindfunctions autodetect jpeg png \
         video4linux2 pulseaudio alsa videofilter rawparse id3demux; do
  [[ -f "$GSTSRC/libgst$p.so" ]] && cp -a "$GSTSRC/libgst$p.so" "$LIB/gstreamer-1.0/"
done
cp -a $ARCHLIB/gstreamer1.0/gstreamer-1.0/gst-plugin-scanner "$APPDIR/usr/libexec/"

# ---- shared library closure (excluding the base system, as AppImage's excludelist) -------
EXCLUDE='^(ld-linux|libc|libm|libdl|librt|libpthread|libresolv|libutil|libnsl|libanl|libgcc_s|libstdc\+\+|libGL|libEGL|libGLX|libGLdispatch|libOpenGL|libdrm|libgbm|libX11|libX11-xcb|libxcb|libxcb-.*|libXext|libXau|libXdmcp|libfontconfig|libfreetype|libharfbuzz|libasound|libpulse|libpulse-simple|libpulsecommon.*|libdbus-1|libudev|libexpat|libz|libuuid|libgpg-error|libcom_err|libsystemd|libwayland-client|libwayland-cursor|libwayland-egl|libxkbcommon|libxkbcommon-x11|libvulkan)\.so'
collect() {
  ldd "$1" 2>/dev/null | awk '/=> \//{print $3}' | while read -r so; do
    base=$(basename "$so")
    [[ "$base" =~ $EXCLUDE ]] && continue
    [[ -e "$LIB/$base" ]] && continue
    cp -L "$so" "$LIB/$base"
    collect "$LIB/$base"
  done
}
while IFS= read -r -d '' f; do
  file -b "$f" | grep -q ELF && collect "$f"
done < <(find "$APPDIR/usr/bin" "$APPDIR/usr/plugins" "$APPDIR/usr/qml" "$LIB/gstreamer-1.0" "$APPDIR/usr/libexec" -type f -print0)

# ---- Qt and launcher configuration ----------------------------------------
cat > "$APPDIR/usr/bin/qt.conf" <<'EOF'
[Paths]
Prefix = ..
Plugins = plugins
QmlImports = qml
Qml2Imports = qml
EOF
cat > "$APPDIR/AppRun" <<'EOF'
#!/bin/sh
# Virtual ATEM Studio AppImage launcher: use only the bundled Qt/QML/GStreamer files.
HERE="$(dirname "$(readlink -f "$0")")"
export LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/usr/plugins"
export QML_IMPORT_PATH="$HERE/usr/qml"
export QML2_IMPORT_PATH="$HERE/usr/qml"
export GST_PLUGIN_SYSTEM_PATH_1_0="$HERE/usr/lib/gstreamer-1.0"
export GST_PLUGIN_PATH_1_0="$HERE/usr/lib/gstreamer-1.0"
export GST_PLUGIN_SCANNER_1_0="$HERE/usr/libexec/gst-plugin-scanner"
export GST_REGISTRY_1_0="${XDG_CACHE_HOME:-$HOME/.cache}/virtual-atem-studio/gst-registry-appimage.bin"
mkdir -p "$(dirname "$GST_REGISTRY_1_0")" 2>/dev/null
exec "$HERE/usr/bin/virtual-atem-studio" "$@"
EOF
chmod +x "$APPDIR/AppRun"
cp "$APPDIR/usr/share/applications/virtual-atem-studio.desktop" "$APPDIR/"
echo "X-AppImage-Version=${VAS_VERSION:-1.2.0}" >> "$APPDIR/virtual-atem-studio.desktop"
cp "$ROOT/resources/icons/virtual-atem-studio.png" "$APPDIR/virtual-atem-studio.png"
cp "$ROOT/resources/icons/virtual-atem-studio.png" "$APPDIR/.DirIcon"
find "$LIB" -name '*.so*' -type f -exec strip --strip-unneeded {} + 2>/dev/null || true

# ---- pack -------------------------------------------------------------------
mkdir -p "$OUT"
IMG="$BUILD/appimage.squashfs"
rm -f "$IMG"
mksquashfs "$APPDIR" "$IMG" -root-owned -noappend -comp zstd -Xcompression-level 19 -quiet
cat "$RUNTIME" "$IMG" > "$OUT/VirtualATEMStudio-x86_64.AppImage"
chmod +x "$OUT/VirtualATEMStudio-x86_64.AppImage"
echo "AppImage: $OUT/VirtualATEMStudio-x86_64.AppImage ($(du -h "$OUT/VirtualATEMStudio-x86_64.AppImage" | cut -f1))"
