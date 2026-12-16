/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2006, 2010 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#pragma once

#include "kotext_export.h"

#include <styles/KoCharacterStyle.h>

#include <QChar>
#include <QColor>
#include <QMetaType>
#include <QString>
#include <QTextOption>

namespace KoText
{
/// For paragraphs each tab definition is represented by this struct.
struct KOTEXT_EXPORT Tab {
    Tab();
    qreal position; ///< distance in ps-points from the edge of the text-shape
    QTextOption::TabType type; ///< Determine which type is used.
    QChar delimiter; ///< If type is DelimitorTab; tab until this char was found in the text.
    KoCharacterStyle::LineType leaderType; // none/single/double
    KoCharacterStyle::LineStyle leaderStyle; // solid/dotted/dash/...
    KoCharacterStyle::LineWeight leaderWeight; // auto/bold/thin/length/percentage/...
    qreal leaderWidth; // the width value if length/percentage
    QColor leaderColor; ///< if color is valid, then use this instead of the (current) text color
    QString leaderText; ///< character to print as the leader (filler of the tabbed space)

    bool operator==(const Tab &tab) const;
};
}

Q_DECLARE_TYPEINFO(KoText::Tab, Q_MOVABLE_TYPE);
Q_DECLARE_METATYPE(KoText::Tab)
