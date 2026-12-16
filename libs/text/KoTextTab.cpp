/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2006 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#include "KoTextTab.h"

KoText::Tab::Tab()
    : position(0.)
    , type(QTextOption::LeftTab)
    , leaderType(KoCharacterStyle::NoLineType)
    , leaderStyle(KoCharacterStyle::NoLineStyle)
    , leaderWeight(KoCharacterStyle::AutoLineWeight)
    , leaderWidth(0)
{
}

bool KoText::Tab::operator==(const Tab &other) const
{
    return other.position == position && other.type == type && other.delimiter == delimiter && other.leaderStyle == leaderStyle
        && other.leaderColor == leaderColor && other.leaderText == leaderText;
}
