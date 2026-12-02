#! /bin/sh
# SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
# SPDX-License-Identifier: BSD-2-Clause
potfilename=calligragemini.pot

source ../kundo2_aware_xgettext.sh

kundo2_aware_xgettext $potfilename `find . -name \*.cpp -o -name \*.h -o -name \*.qml`
