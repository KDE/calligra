/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2011 Paul Mendez <paulestebanms@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KPrSlidesManagerView.h"

#include <KIconLoader>

#include <QContextMenuEvent>
#include <QDrag>
#include <QMimeData>
#include <QPainter>
#include <QWheelEvent>

KPrSlidesManagerView::KPrSlidesManagerView(QWidget *parent)
    : QListView(parent)
{
    setResizeMode(QListView::Adjust);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setDragEnabled(true);
    setAcceptDrops(true);
    setSpacing(0);
}

QSize KPrSlidesManagerView::sizeHint() const
{
    return QSize(192, QListView::sizeHint().height());
}

void KPrSlidesManagerView::paintEvent(QPaintEvent *event)
{
    QListView::paintEvent(event);
    if (m_dropRow < 0) {
        return;
    }

    const int count = model()->rowCount();
    int y = 1;
    if (m_dropRow < count) {
        y = visualRect(model()->index(m_dropRow, 0)).top();
    } else if (count > 0) {
        y = visualRect(model()->index(count - 1, 0)).bottom();
    }

    QPainter painter(viewport());
    painter.setPen(QPen(palette().brush(QPalette::Highlight), 2));
    painter.drawLine(4, y, viewport()->width() - 4, y);
}

void KPrSlidesManagerView::contextMenuEvent(QContextMenuEvent *event)
{
    Q_EMIT requestContextMenu(event->globalPos());
}

void KPrSlidesManagerView::startDrag(Qt::DropActions supportedActions)
{
    const auto indexes = selectionModel()->selectedIndexes();
    if (indexes.isEmpty()) {
        return;
    }
    if (auto *data = model()->mimeData(indexes)) {
        auto *drag = new QDrag(this);
        drag->setPixmap(createDragPixmap());
        drag->setMimeData(data);
        drag->exec(supportedActions, Qt::MoveAction);
    }
}

void KPrSlidesManagerView::dragEnterEvent(QDragEnterEvent *event)
{
    const auto *source = qobject_cast<KPrSlidesManagerView *>(event->source());
    if (source && source->parentWidget() == parentWidget() && model()->canDropMimeData(event->mimeData(), Qt::MoveAction, -1, -1, {})) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void KPrSlidesManagerView::dragMoveEvent(QDragMoveEvent *event)
{
    QListView::dragMoveEvent(event);
    event->acceptProposedAction();
    m_dropRow = dropRow(event->position().y());
    viewport()->update();
}

void KPrSlidesManagerView::dragLeaveEvent(QDragLeaveEvent *event)
{
    QListView::dragLeaveEvent(event);
    m_dropRow = -1;
    viewport()->update();
}

void KPrSlidesManagerView::dropEvent(QDropEvent *event)
{
    m_dropRow = -1;
    viewport()->update();
    if (model()->dropMimeData(event->mimeData(), Qt::MoveAction, dropRow(event->position().y()), -1, {})) {
        // The models perform the entire move. Avoid a second removal by the drag source.
        event->setDropAction(Qt::IgnoreAction);
        event->accept();
    }
}

int KPrSlidesManagerView::dropRow(int y) const
{
    const int count = model()->rowCount();
    for (int row = 0; row < count; ++row) {
        if (y < visualRect(model()->index(row, 0)).center().y()) {
            return row;
        }
    }
    return count;
}

void KPrSlidesManagerView::focusOutEvent(QFocusEvent *event)
{
    QListView::focusOutEvent(event);
    Q_EMIT focusChanged();
}

void KPrSlidesManagerView::focusInEvent(QFocusEvent *event)
{
    QListView::focusInEvent(event);
    Q_EMIT focusChanged();
}

void KPrSlidesManagerView::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        if (event->angleDelta().y() > 0) {
            Q_EMIT zoomIn();
        } else if (event->angleDelta().y() < 0) {
            Q_EMIT zoomOut();
        }
        event->accept();
    } else {
        QListView::wheelEvent(event);
    }
}

QPixmap KPrSlidesManagerView::createDragPixmap() const
{
    const QModelIndexList selectedIndexes = selectionModel()->selectedIndexes();
    Q_ASSERT(!selectedIndexes.isEmpty());

    const int itemCount = selectedIndexes.count();

    // If more than one item is dragged, align the items inside a
    // rectangular grid. The maximum grid size is limited to 4 x 4 items.
    int xCount = 2;
    int size = (KIconLoader::SizeHuge + KIconLoader::SizeEnormous) / 2;
    if (itemCount > 9) {
        xCount = 4;
        size = KIconLoader::SizeMedium;
    } else if (itemCount > 4) {
        xCount = 3;
        size = KIconLoader::SizeLarge;
    }

    if (itemCount < xCount) {
        xCount = itemCount;
    }

    int yCount = itemCount / xCount;
    if (itemCount % xCount != 0) {
        ++yCount;
    }

    if (yCount > xCount) {
        yCount = xCount;
    }

    // Draw the selected items into the grid cells
    QPixmap dragPixmap(xCount * size + xCount - 1, yCount * size + yCount - 1);
    dragPixmap.fill(Qt::transparent);

    QPainter painter(&dragPixmap);
    int x = 0;
    int y = 0;
    for (const QModelIndex &selectedIndex : selectedIndexes) {
        const QIcon icon = (model()->data(selectedIndex, Qt::DecorationRole)).value<QIcon>();
        painter.drawPixmap(x, y, icon.pixmap(size, size));

        x += size + 1;
        if (x >= dragPixmap.width()) {
            x = 0;
            y += size + 1;
        }
        if (y >= dragPixmap.height()) {
            break;
        }
    }

    return dragPixmap;
}
