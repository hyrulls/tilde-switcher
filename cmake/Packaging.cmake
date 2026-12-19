# SPDX-License-Identifier: GPL-3.0-or-later
# CPack: Debian package (white paper 11.4). Windows MSI/EXE are built with WiX
# (packaging/windows), AppImage with linuxdeploy (packaging/linux/appimage).
set(CPACK_PACKAGE_NAME "virtual-atem-studio")
set(CPACK_PACKAGE_VENDOR "Virtual ATEM Studio Project")
set(CPACK_PACKAGE_CONTACT "Virtual ATEM Studio <maintainers@virtual-atem-studio.invalid>")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Software-based live production video switcher")
set(CPACK_PACKAGE_DESCRIPTION
"Virtual ATEM Studio is a live production switcher that runs on an ordinary
computer: Preview/Program, CUT/AUTO transitions, chroma key, PIP, lower
thirds, an 8-channel audio mixer, recording, RTMP/SRT streaming and a
virtual camera, with a hardware-adaptive operating profile.")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSES/THIRD_PARTY.md")

if(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT) # virtual-atem-studio_1.1.0_amd64.deb
    set(CPACK_DEBIAN_PACKAGE_SECTION "video")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON) # library package names (incl. t64) come from dpkg-shlibdeps
    # Runtime modules that are loaded dynamically and cannot be detected by shlibdeps.
    set(CPACK_DEBIAN_PACKAGE_DEPENDS
        "libqt6sql6-sqlite, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-window, qml6-module-qtquick-templates, qml6-module-qtquick-dialogs, qml6-module-qtqml-workerscript, qml6-module-qtqml-models, qml6-module-qt-labs-folderlistmodel, qml6-module-qtcore, gstreamer1.0-plugins-base (>= 1.20), gstreamer1.0-plugins-good (>= 1.20), gstreamer1.0-plugins-bad (>= 1.20), gstreamer1.0-libav (>= 1.20), gstreamer1.0-x (>= 1.20)")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "gstreamer1.0-pipewire | gstreamer1.0-pulseaudio, gstreamer1.0-vaapi, v4l2loopback-dkms")
    set(CPACK_DEBIAN_PACKAGE_SUGGESTS "gstreamer1.0-plugins-ugly")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "${PROJECT_HOMEPAGE_URL}")
endif()

include(CPack)
