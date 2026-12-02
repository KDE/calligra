/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2012 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "Constants.h"

#include <part/KWDocument.h>
#include <stage/part/KPrDocument.h>

#include <QGuiApplication>
#include <QScreen>

Constants::Constants(QObject *parent)
    : QObject(parent)
{
    // The window updates these once it is shown, start from a sensible default.
    const QSize size = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->availableSize() * 3 / 4 : QSize(1280, 720);
    m_windowWidth = size.width();
    m_windowHeight = size.height();
    m_gridWidth = m_windowWidth / gridColumns();
    m_gridHeight = m_windowHeight / gridRows();
    m_toolbarButtonSize = m_gridHeight;
    m_toolbarHeight = (m_gridHeight * gridRows()) / 12.55814; // magic number which /should/ yield a nice, solid 84 if we're running at 1080p
}

int Constants::animationDuration() const
{
    return 150;
}

qreal Constants::gridHeight() const
{
    return m_gridHeight;
}

void Constants::setGridHeight(qreal height)
{
    m_gridHeight = height;
    m_windowHeight = height * gridRows();
    m_toolbarButtonSize = m_gridHeight;
    m_toolbarHeight = (m_gridHeight * gridRows()) / 12.55814; // magic number which /should/ yield a nice, solid 84 if we're running at 1080p
    emit gridSizeChanged();
}

qreal Constants::gridWidth() const
{
    return m_gridWidth;
}

void Constants::setGridWidth(qreal width)
{
    m_gridWidth = width;
    m_windowWidth = width * gridColumns();
    m_toolbarButtonSize = m_gridHeight;
    m_toolbarHeight = (m_gridHeight * gridRows()) / 12.55814; // magic number which /should/ yield a nice, solid 84 if we're running at 1080p
    emit gridSizeChanged();
}

qreal Constants::toolbarButtonSize() const
{
    return m_toolbarButtonSize;
}

qreal Constants::toolbarHeight() const
{
    return m_toolbarHeight;
}

int Constants::gridRows() const
{
    if (isLandscape())
        return 12;
    return 18;
}

int Constants::gridColumns() const
{
    return 12;
}

qreal Constants::defaultMargin() const
{
    return 0.1 * m_gridHeight;
}

qreal Constants::smallFontSize() const
{
    return 0.2 * m_gridHeight;
}

qreal Constants::defaultFontSize() const
{
    return 0.3 * m_gridHeight;
}

qreal Constants::largeFontSize() const
{
    return 0.4 * m_gridHeight;
}

qreal Constants::hugeFontSize() const
{
    return 0.9 * m_gridHeight;
}

bool Constants::isLandscape() const
{
    return m_windowHeight < m_windowWidth;
}

QString Constants::wordsMimeType() const
{
    return QStringLiteral(WORDS_MIME_TYPE);
}

QString Constants::stageMimeType() const
{
    return QStringLiteral(STAGE_MIME_TYPE);
}
