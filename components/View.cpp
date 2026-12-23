/*
 * This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2013 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 *
 */

#include "View.h"

#include <QCoreApplication>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsWidget>
#include <QPainter>
#include <QPointer>
#include <QQuickWindow>
#include <QStyleOptionGraphicsItem>
#include <QTimer>

#include "Document.h"
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoToolProxy.h>
#include <KoZoomController.h>

using namespace Calligra::Components;

class View::Private
{
public:
    Private(View *qq)
        : q{qq}
        , document{nullptr}
        , canvas{nullptr}
    {
    }

    void updateCanvas();
    void setCanvas(QGraphicsWidget *newCanvas);
    bool sendEvent(QEvent *event);
    void setActive(bool newActive);
    void sendMouseEvent(QMouseEvent *event, QEvent::Type type);
    void sendLeftButtonEvent(const QPointF &position, QEvent::Type type);

    View *q;

    Document *document;
    QPointer<QGraphicsWidget> canvas;

    // Only used to deliver input events to the canvas
    QGraphicsScene inputScene;
    bool active = false;

    QTimer updateTimer;
};

View::View(QQuickItem *parent)
    : QQuickPaintedItem{parent}
    , d{new Private{this}}
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setFlag(QQuickItem::ItemAcceptsInputMethod);

    // Canvases like the Sheets one repaint with QGraphicsItem::update()
    connect(&d->inputScene, &QGraphicsScene::changed, this, [this]() {
        update();
    });
}

View::~View()
{
    // The canvas belongs to the document
    d->setCanvas(nullptr);
    delete d;
}

void View::paint(QPainter *painter)
{
    if (!d->document || !d->canvas) {
        return;
    }

    // TODO: This should probably be double-buffered to prevent flickering
    QStyleOptionGraphicsItem option;
    option.exposedRect = QRectF{0, 0, width(), height()};
    option.rect = option.exposedRect.toAlignedRect();
    // The canvas leaves its zoom on the painter
    painter->save();
    d->canvas->paint(painter, &option);
    painter->restore();

    // Items on the canvas, like the Sheets cell editor
    const auto children = d->canvas->childItems();
    for (QGraphicsItem *child : children) {
        auto proxy = qgraphicsitem_cast<QGraphicsProxyWidget *>(child);
        if (proxy && proxy->isVisible() && proxy->widget()) {
            painter->save();
            painter->translate(proxy->scenePos());
            proxy->widget()->render(painter, QPoint(), QRegion(), QWidget::DrawWindowBackground | QWidget::DrawChildren);
            painter->restore();
        }
    }
}

Document *View::document() const
{
    return d->document;
}

void View::setDocument(Document *newValue)
{
    if (newValue != d->document) {
        if (d->document) {
            disconnect(d->document, &Document::requestViewUpdate, this, &QQuickItem::update);
        }

        d->document = newValue;
        connect(d->document, &Document::statusChanged, this, [&]() {
            d->updateCanvas();
        });
        connect(d->document, &Document::requestViewUpdate, this, &QQuickItem::update);

        d->updateCanvas();
        Q_EMIT documentChanged();
    }
}

float View::zoom() const
{
    if (d->document && d->document->zoomController()) {
        return d->document->zoomController()->zoomAction()->effectiveZoom();
    }

    return -1.f;
}

void View::setZoom(float newValue)
{
    if (zoom() == newValue)
        return;

    if (d->document && d->document->zoomController()) {
        d->document->zoomController()->setZoom(KoZoomMode::ZOOM_CONSTANT, newValue);
        update();
    }
}

void View::click(const QPointF &position)
{
    forceActiveFocus(Qt::MouseFocusReason);
    d->sendLeftButtonEvent(position, QEvent::GraphicsSceneMousePress);
    d->sendLeftButtonEvent(position, QEvent::GraphicsSceneMouseRelease);
}

void View::beginSelection(const QPointF &position, bool word)
{
    if (word) {
        // The tool proxy turns the second press into a double click
        click(position);
    } else {
        forceActiveFocus(Qt::MouseFocusReason);
    }
    d->sendLeftButtonEvent(position, QEvent::GraphicsSceneMousePress);
}

void View::extendSelection(const QPointF &position)
{
    d->sendLeftButtonEvent(position, QEvent::GraphicsSceneMouseMove);
}

void View::endSelection(const QPointF &position)
{
    d->sendLeftButtonEvent(position, QEvent::GraphicsSceneMouseRelease);
}

void View::ensureCursorVisible()
{
    const QRect cursor = inputMethodQuery(Qt::ImCursorRectangle).toRect();
    if (cursor.height() > 0 && d->document && d->document->canvasController()) {
        d->document->canvasController()->ensureVisible(cursor.adjusted(0, 0, 1, 0), false);
    }
}

void View::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    if (d->canvas) {
        d->canvas->setGeometry(newGeometry);
    }
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
}

void View::mousePressEvent(QMouseEvent *event)
{
    forceActiveFocus(Qt::MouseFocusReason);
    d->sendMouseEvent(event, QEvent::GraphicsSceneMousePress);
    // Accept to receive the move and release events
    event->accept();
}

void View::mouseMoveEvent(QMouseEvent *event)
{
    d->sendMouseEvent(event, QEvent::GraphicsSceneMouseMove);
}

void View::mouseReleaseEvent(QMouseEvent *event)
{
    d->sendMouseEvent(event, QEvent::GraphicsSceneMouseRelease);
}

void View::mouseDoubleClickEvent(QMouseEvent *event)
{
    // Qt Quick already delivered this click as a press, from which the tool
    // proxy detects double clicks: sending it again makes it a triple click
    event->accept();
}

void View::keyPressEvent(QKeyEvent *event)
{
    if (!d->sendEvent(event)) {
        QQuickPaintedItem::keyPressEvent(event);
    }
}

void View::keyReleaseEvent(QKeyEvent *event)
{
    if (!d->sendEvent(event)) {
        QQuickPaintedItem::keyReleaseEvent(event);
    }
}

void View::inputMethodEvent(QInputMethodEvent *event)
{
    if (!d->sendEvent(event)) {
        QQuickPaintedItem::inputMethodEvent(event);
    }
}

void View::focusInEvent(QFocusEvent *event)
{
    QQuickPaintedItem::focusInEvent(event);
    d->setActive(true);
}

void View::focusOutEvent(QFocusEvent *event)
{
    QQuickPaintedItem::focusOutEvent(event);
    d->setActive(false);
}

QVariant View::inputMethodQuery(Qt::InputMethodQuery query) const
{
    if (d->document && d->canvas && d->document->canvasController()) {
        KoCanvasBase *canvasBase = d->document->canvasController()->canvas();
        if (canvasBase && canvasBase->toolProxy() && canvasBase->viewConverter()) {
            return canvasBase->toolProxy()->inputMethodQuery(query, *canvasBase->viewConverter());
        }
    }
    return QQuickPaintedItem::inputMethodQuery(query);
}

void View::Private::updateCanvas()
{
    if (document && document->status() == DocumentStatus::Loaded) {
        setCanvas(document->canvas());
        if (canvas) {
            canvas->setGeometry(0, 0, q->width(), q->height());
        }
        q->update();
    } else {
        setCanvas(nullptr);
    }
}

void View::Private::setCanvas(QGraphicsWidget *newCanvas)
{
    if (canvas == newCanvas) {
        return;
    }

    if (canvas && canvas->scene() == &inputScene) {
        inputScene.removeItem(canvas);
    }

    canvas = newCanvas;

    // Do not take the canvas away from another scene
    if (canvas && !canvas->scene()) {
        inputScene.addItem(canvas);
        if (active) {
            canvas->setFocus(Qt::OtherFocusReason);
        }
    }
}

void View::Private::setActive(bool newActive)
{
    if (active == newActive) {
        return;
    }
    active = newActive;

    // The canvas only has focus, and the text tool only shows its caret, in an active scene
    QEvent event(active ? QEvent::WindowActivate : QEvent::WindowDeactivate);
    QCoreApplication::sendEvent(&inputScene, &event);
    if (active && canvas && canvas->scene() == &inputScene) {
        canvas->setFocus(Qt::OtherFocusReason);
    }
    q->update();
}

bool View::Private::sendEvent(QEvent *event)
{
    if (!canvas || canvas->scene() != &inputScene) {
        return false;
    }
    // Keys go to the focused item, which can be on the canvas, like the Sheets cell editor
    QGraphicsItem *target = canvas;
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease || event->type() == QEvent::InputMethod) {
        if (QGraphicsItem *focusItem = inputScene.focusItem()) {
            target = focusItem;
        }
    }
    event->setAccepted(false);
    inputScene.sendEvent(target, event);
    return event->isAccepted();
}

void View::Private::sendMouseEvent(QMouseEvent *event, QEvent::Type type)
{
    if (type == QEvent::GraphicsSceneMousePress) {
        Q_EMIT q->aboutToPress(event->position());
    }

    // The canvas is at our origin
    QGraphicsSceneMouseEvent sceneEvent(type);
    sceneEvent.setPos(event->position());
    sceneEvent.setScenePos(event->position());
    sceneEvent.setScreenPos(event->globalPosition().toPoint());
    sceneEvent.setButton(event->button());
    sceneEvent.setButtons(event->buttons());
    sceneEvent.setModifiers(event->modifiers());
    if (event->button() != Qt::NoButton) {
        sceneEvent.setButtonDownPos(event->button(), event->position());
        sceneEvent.setButtonDownScenePos(event->button(), event->position());
        sceneEvent.setButtonDownScreenPos(event->button(), event->globalPosition().toPoint());
    }
    sendEvent(&sceneEvent);
}

void View::Private::sendLeftButtonEvent(const QPointF &position, QEvent::Type type)
{
    const bool move = type == QEvent::GraphicsSceneMouseMove;
    const Qt::MouseButtons buttons = type == QEvent::GraphicsSceneMouseRelease ? Qt::NoButton : Qt::LeftButton;
    // Only carries the position and buttons to the scene event
    QMouseEvent event(QEvent::MouseMove, position, q->mapToGlobal(position), move ? Qt::NoButton : Qt::LeftButton, buttons, Qt::NoModifier);
    sendMouseEvent(&event, type);
}
