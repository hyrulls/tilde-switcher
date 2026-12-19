# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Test)
foreach(t switcher compositor config macro audiomath supersource vcam)
    add_executable(tst_${t} tst_${t}.cpp)
    target_link_libraries(tst_${t} PRIVATE vascore Qt6::Test)
    add_test(NAME ${t} COMMAND tst_${t})
    set_tests_properties(${t} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()
