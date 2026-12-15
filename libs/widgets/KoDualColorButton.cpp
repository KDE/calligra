/* This file is part of the KDE libraries
   SPDX-FileCopyrightText: 1999 Daniel M. Duley <mosfet@kde.org>

   SPDX-License-Identifier: LGPL-2.0-only
*/

#include "KoDualColorButton.h"
#include <QColor>
#include <kcolormimedata.h>

#include "dcolorarrow.xbm"
#include "dcolorreset.xpm"

#include <QColorDialog>

#include <QApplication>
#include <QBrush>
#include <QDrag>
#include <QDragEnterEvent>
#include <QPainter>
#include <qdrawutil.h>

class Q_DECL_HIDDEN KoDualColorButton::Private
{
public:
    Private(const QColor &fgColor, const QColor &bgColor, QWidget *_dialogParent)
        : dialogParent(_dialogParent)
        , dragFlag(false)
        , miniCtlFlag(false)
        , foregroundColor(fgColor)
        , backgroundColor(bgColor)
    {
        updateArrows();
        resetPixmap = QPixmap((const char **)dcolorreset_xpm);

        popDialog = true;
    }

    void updateArrows()
    {
        arrowBitmap = QPixmap(12, 12);
        arrowBitmap.fill(Qt::transparent);

        QPainter p(&arrowBitmap);
        p.setPen(QPen(dialogParent->palette().windowText().color(), 0));

        // arrow pointing left
        p.drawLine(0, 3, 7, 3);
        p.drawLine(1, 2, 1, 4);
        p.drawLine(2, 1, 2, 5);
        p.drawLine(3, 0, 3, 6);

        // arrow pointing down
        p.drawLine(8, 4, 8, 11);
        p.drawLine(5, 8, 11, 8);
        p.drawLine(6, 9, 10, 9);
        p.drawLine(7, 10, 9, 10);
    }

    QWidget *dialogParent;

    QPixmap arrowBitmap;
    QPixmap resetPixmap;
    bool dragFlag, miniCtlFlag;
    QColor foregroundColor;
    QColor backgroundColor;
    QPoint dragPosition;
    Selection tmpSelection;
    bool popDialog;

    void init(KoDualColorButton *q);
};

void KoDualColorButton::Private::init(KoDualColorButton *q)
{
    if (q->sizeHint().isValid())
        q->setMinimumSize(q->sizeHint());

    q->setAcceptDrops(true);
}

KoDualColorButton::KoDualColorButton(const QColor &foregroundColor, const QColor &backgroundColor, QWidget *parent, QWidget *dialogParent)
    : QWidget(parent)
    , d(new Private(foregroundColor, backgroundColor, dialogParent))
{
    d->init(this);
}

KoDualColorButton::~KoDualColorButton()
{
    delete d;
}

QColor KoDualColorButton::foregroundColor() const
{
    return d->foregroundColor;
}

QColor KoDualColorButton::backgroundColor() const
{
    return d->backgroundColor;
}

bool KoDualColorButton::popDialog() const
{
    return d->popDialog;
}

QSize KoDualColorButton::sizeHint() const
{
    return QSize(34, 34);
}

void KoDualColorButton::setForegroundColor(const QColor &color)
{
    d->foregroundColor = color;
    repaint();
}

void KoDualColorButton::setBackgroundColor(const QColor &color)
{
    d->backgroundColor = color;
    repaint();
}

void KoDualColorButton::setPopDialog(bool popDialog)
{
    d->popDialog = popDialog;
}

void KoDualColorButton::metrics(QRect &foregroundRect, QRect &backgroundRect)
{
    foregroundRect = QRect(0, 0, width() - 14, height() - 14);
    backgroundRect = QRect(14, 14, width() - 14, height() - 14);
}

void KoDualColorButton::paintEvent(QPaintEvent *)
{
    QRect foregroundRect;
    QRect backgroundRect;

    QPainter painter(this);

    metrics(foregroundRect, backgroundRect);

    QBrush defBrush = palette().brush(QPalette::Button);
    QBrush foregroundBrush(d->foregroundColor, Qt::SolidPattern);
    QBrush backgroundBrush(d->backgroundColor, Qt::SolidPattern);

    qDrawShadeRect(&painter, backgroundRect, palette(), false, 1, 0, isEnabled() ? &backgroundBrush : &defBrush);

    qDrawShadeRect(&painter, foregroundRect, palette(), false, 1, 0, isEnabled() ? &foregroundBrush : &defBrush);

    painter.setPen(palette().color(QPalette::Shadow));

    painter.drawPixmap(foregroundRect.right() + 2, 1, d->arrowBitmap);
    painter.drawPixmap(1, foregroundRect.bottom() + 2, d->resetPixmap);
}

void KoDualColorButton::dragEnterEvent(QDragEnterEvent *event)
{
    event->setAccepted(isEnabled() && KColorMimeData::canDecode(event->mimeData()));
}

void KoDualColorButton::dropEvent(QDropEvent *event)
{
    Q_UNUSED(event);
    /*  QColor color = KColorMimeData::fromMimeData( event->mimeData() );

      if ( color.isValid() ) {
        if ( d->selection == Foreground ) {
          d->foregroundColor = color;
          Q_EMIT foregroundColorChanged( color );
        } else {
          d->backgroundColor = color;
          Q_EMIT backgroundColorChanged( color );
        }

        repaint();
      }
    */
}

void KoDualColorButton::mousePressEvent(QMouseEvent *event)
{
    QRect foregroundRect;
    QRect backgroundRect;

    metrics(foregroundRect, backgroundRect);

    d->dragPosition = event->pos();

    d->dragFlag = false;

    if (foregroundRect.contains(d->dragPosition)) {
        d->tmpSelection = Foreground;
        d->miniCtlFlag = false;
    } else if (backgroundRect.contains(d->dragPosition)) {
        d->tmpSelection = Background;
        d->miniCtlFlag = false;
    } else if (event->pos().x() > foregroundRect.width()) {
        // We handle the swap and reset controls as soon as the mouse is
        // is pressed and ignore further events on this click (mosfet).

        QColor tmp = d->foregroundColor;
        d->foregroundColor = d->backgroundColor;
        d->backgroundColor = tmp;

        Q_EMIT backgroundColorChanged(d->backgroundColor);
        Q_EMIT foregroundColorChanged(d->foregroundColor);

        d->miniCtlFlag = true;
    } else if (event->pos().x() < backgroundRect.x()) {
        d->foregroundColor = QColor(Qt::black);
        d->backgroundColor = QColor(Qt::white);

        Q_EMIT backgroundColorChanged(d->backgroundColor);
        Q_EMIT foregroundColorChanged(d->foregroundColor);

        d->miniCtlFlag = true;
    }
    repaint();
}

void KoDualColorButton::mouseMoveEvent(QMouseEvent *event)
{
    if (!d->miniCtlFlag) {
        int delay = QApplication::startDragDistance();

        if (event->position().x() >= d->dragPosition.x() + delay || event->position().x() <= d->dragPosition.x() - delay
            || event->position().y() >= d->dragPosition.y() + delay || event->position().y() <= d->dragPosition.y() - delay) {
            KColorMimeData::createDrag(d->tmpSelection == Foreground ? d->foregroundColor : d->backgroundColor, this)->exec(Qt::CopyAction);
            d->dragFlag = true;
        }
    }
}

void KoDualColorButton::mouseReleaseEvent(QMouseEvent *event)
{
    d->dragFlag = false;

    if (d->miniCtlFlag)
        return;

    d->miniCtlFlag = false;

    QRect foregroundRect;
    QRect backgroundRect;
    metrics(foregroundRect, backgroundRect);

    if (foregroundRect.contains(event->pos())) {
        if (d->tmpSelection == Foreground) {
            if (d->popDialog) {
                QColor c = d->foregroundColor;
                c = QColorDialog::getColor(c, this);
                if (c.isValid()) {
                    d->foregroundColor = c;
                    Q_EMIT foregroundColorChanged(d->foregroundColor);
                }
            } else
                Q_EMIT pleasePopDialog(d->foregroundColor);
        } else {
            d->foregroundColor = d->backgroundColor;
            Q_EMIT foregroundColorChanged(d->foregroundColor);
        }
    } else if (backgroundRect.contains(event->pos())) {
        if (d->tmpSelection == Background) {
            if (d->popDialog) {
                QColor c = d->backgroundColor;
                c = QColorDialog::getColor(c, this);
                if (c.isValid()) {
                    d->backgroundColor = c;
                    Q_EMIT backgroundColorChanged(d->backgroundColor);
                }
            } else
                Q_EMIT pleasePopDialog(d->backgroundColor);
        } else {
            d->backgroundColor = d->foregroundColor;
            Q_EMIT backgroundColorChanged(d->backgroundColor);
        }
    }

    repaint();
}

void KoDualColorButton::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);

    switch (event->type()) {
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
        d->updateArrows();
    default:
        break;
    }
}
