/*
 * SPDX-FileCopyrightText: 2011 Paul Mendez <paulestebanms@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QListView>

class KPrSlidesManagerView : public QListView
{
    Q_OBJECT

public:
    explicit KPrSlidesManagerView(QWidget *parent = nullptr);
    QSize sizeHint() const override;

Q_SIGNALS:
    void requestContextMenu(const QPoint &globalPosition);
    void focusChanged();
    void zoomIn();
    void zoomOut();

protected:
    void paintEvent(QPaintEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void startDrag(Qt::DropActions supportedActions) override;
    void dropEvent(QDropEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    int dropRow(int y) const;
    QPixmap createDragPixmap() const;
    int m_dropRow = -1;
};
