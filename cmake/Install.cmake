# SPDX-License-Identifier: GPL-3.0-or-later
# Install layout (white paper 11.6). User data is NEVER written to these folders.
include(GNUInstallDirs)
if(WIN32)
    install(TARGETS tilde-switcher RUNTIME DESTINATION .)
    install(FILES README.md LICENSES/THIRD_PARTY.md DESTINATION docs)
else()
    install(TARGETS tilde-switcher RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/linux/tilde-switcher.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES resources/icons/tilde-switcher.svg
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    install(FILES packaging/linux/io.github.hyrulls.tilde_switcher.metainfo.xml
            DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES README.md docs/PANDUAN_PENGGUNA.md LICENSES/THIRD_PARTY.md
            DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/tilde-switcher)
endif()
