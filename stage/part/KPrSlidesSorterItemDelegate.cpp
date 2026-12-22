/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2011 Paul Mendez <paulestebanms@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or ( at your option ) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "KPrSlidesSorterItemDelegate.h"

#include <QPainter>
#include <QStyle>
#include <QWidget>

KPrSlidesSorterItemDelegate::KPrSlidesSorterItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

KPrSlidesSorterItemDelegate::~KPrSlidesSorterItemDelegate() = default;

namespace
{
constexpr int thumbnailMargin = 8;

QRect titleRect(const QStyleOptionViewItem &option)
{
    QRect rect = option.rect.adjusted(thumbnailMargin, 0, -thumbnailMargin, -4);
    rect.setTop(rect.bottom() - option.fontMetrics.height() - 2);
    return rect;
}
}

void KPrSlidesSorterItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem item(option);
    initStyleOption(&item, index);
    painter->save();
    if (item.state & QStyle::State_Selected) {
        auto highlight = item.palette.color(QPalette::Highlight);
        highlight.setAlphaF(0.16);
        painter->fillRect(item.rect, highlight);
        const auto leadingEdge = QRect(item.rect.topLeft(), QSize(2, item.rect.height()));
        painter->fillRect(QStyle::visualRect(item.direction, item.rect, leadingEdge), item.palette.highlight());
    }

    QRect thumbnail = item.rect.adjusted(thumbnailMargin, thumbnailMargin, -thumbnailMargin, 0);
    const QRect title = titleRect(item);
    thumbnail.setBottom(title.top() - 3);
    const QSize iconSize = item.icon.actualSize(thumbnail.size().boundedTo(item.decorationSize));
    if (!iconSize.isEmpty()) {
        thumbnail = QStyle::alignedRect(item.direction, Qt::AlignCenter, iconSize, thumbnail);
        item.icon.paint(painter, thumbnail);
        painter->setPen(item.palette.color(QPalette::Mid));
        painter->drawRect(thumbnail.adjusted(0, 0, -1, -1));
    }
    painter->setFont(item.font);
    painter->setPen(item.palette.color(QPalette::Text));
    painter->drawText(title, Qt::AlignCenter, item.fontMetrics.elidedText(item.text, Qt::ElideRight, title.width()));
    painter->restore();
}

QSize KPrSlidesSorterItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem item(option);
    initStyleOption(&item, index);
    return QSize(item.decorationSize.width() + 2 * thumbnailMargin, item.decorationSize.height() + item.fontMetrics.height() + 18);
}

void KPrSlidesSorterItemDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const
{
    editor->setGeometry(titleRect(option));
}
