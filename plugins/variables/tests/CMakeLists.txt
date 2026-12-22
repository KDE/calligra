# SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
# SPDX-License-Identifier: BSD-2-Clause

include_directories(${CMAKE_SOURCE_DIR}/libs/odf/tests)

ecm_add_test(
    TestPlaceholderVariable.cpp
    ../PlaceholderVariable.cpp
    TEST_NAME TestPlaceholderVariable
    NAME_PREFIX "plugins-variables-"
    LINK_LIBRARIES kotext Qt6::Test KF6::I18n
)
