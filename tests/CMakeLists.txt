# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Test)
foreach(t switcher compositor config macro audiomath supersource vcam)
    add_executable(tst_${t} tst_${t}.cpp)
    target_link_libraries(tst_${t} PRIVATE vascore Qt6::Test)
    add_test(NAME ${t} COMMAND tst_${t})
    set_tests_properties(${t} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

# Whole-engine stress / edge-case test (about 75 s). Linux only: it checks recordings with
# gst-discoverer-1.0 (gstreamer1.0-plugins-base-apps) and reads /proc. Run it under ASan/TSan too.
if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GSTSTRESS REQUIRED IMPORTED_TARGET gstreamer-1.0)
    add_executable(tst_stress stress/tst_stress.cpp)
    target_link_libraries(tst_stress PRIVATE vascore Qt6::Test PkgConfig::GSTSTRESS)
    add_test(NAME stress COMMAND tst_stress)
    set_tests_properties(stress PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 600 LABELS "long")
endif()
