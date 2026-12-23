/*
 * This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2013 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 *
 */

#include "ViewController.h"
#include <KoToolManager.h>

#include <QDebug>
#include <QMetaProperty>
#include <QPainter>
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QSGTransformNode>
#include <QTimer>

#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoShapeManager.h>
#include <KoZoomMode.h>

#include "Document.h"
#include "View.h"

using namespace Calligra::Components;

class ViewController::Private
{
public:
    Private()
        : view{nullptr}
        , flickable{nullptr}
        , canvasController{nullptr}
        , lastX{0.f}
        , lastY{0.f}
        , ignoreOffsetChange{false}
        , ignoreFlickableChange{false}
        , minimumZoom{.5f}
        , minimumZoomFitsWidth{false}
        , zoom{1.f}
        , zoomChange{0.f}
        , maximumZoom{2.f}
        , useZoomProxy{true}
        , zoomProxy{nullptr}
        , zoomTimer{nullptr}
    {
    }

    ViewController *q;

    View *view;
    QQuickItem *flickable;

    KoCanvasController *canvasController;

    float lastX;
    float lastY;
    bool ignoreOffsetChange;
    bool ignoreFlickableChange;

    float minimumZoom;
    bool minimumZoomFitsWidth;
    float zoom;
    float zoomChange;
    float maximumZoom;

    bool useZoomProxy;
    QImage *zoomProxy;
    QTimer *zoomTimer;
    QVector3D zoomCenter;

    QSizeF documentSize;
};

ViewController::ViewController(QQuickItem *parent)
    : QQuickItem{parent}
    , d{new Private}
{
    setFlag(QQuickItem::ItemHasContents, true);

    KoZoomMode::setMinimumZoom(d->minimumZoom);
    KoZoomMode::setMaximumZoom(d->maximumZoom);

    d->zoomTimer = new QTimer{this};
    d->zoomTimer->setInterval(150);
    d->zoomTimer->setSingleShot(true);
    connect(d->zoomTimer, &QTimer::timeout, this, &ViewController::zoomTimeout);
}

ViewController::~ViewController()
{
    delete d;
}

View *ViewController::view() const
{
    return d->view;
}

void ViewController::setView(View *newView)
{
    if (newView != d->view) {
        if (d->view) {
            if (d->view->document()) {
                if (d->canvasController) {
                    disconnect(d->canvasController->proxyObject,
                               &KoCanvasControllerProxyObject::moveDocumentOffset,
                               this,
                               &ViewController::documentOffsetChanged);
                }
                d->view->document()->disconnect(this);
            }
            disconnect(d->view, &View::documentChanged, this, &ViewController::documentChanged);
        }

        d->view = newView;
        connect(d->view, &View::documentChanged, this, &ViewController::documentChanged);

        if (d->view->document()) {
            documentChanged();
        } else {
            d->canvasController = nullptr;
        }

        Q_EMIT viewChanged();
    }
}

QQuickItem *ViewController::flickable() const
{
    return d->flickable;
}

void ViewController::setFlickable(QQuickItem *item)
{
    if (item != d->flickable) {
        if (item && item->metaObject()->indexOfProperty("contentWidth") == -1) {
            qWarning() << Q_FUNC_INFO << "Item does not seem to be a flickable, ignoring.";
            return;
        }

        flickableWidthChanged();

        d->flickable = item;

        if (item) {
            documentSizeChanged();
            const auto *metaObject = item->metaObject();
            const auto slot = staticMetaObject.method(staticMetaObject.indexOfSlot("contentPositionChanged()"));
            for (const char *name : {"contentX", "contentY"}) {
                const int index = metaObject->indexOfProperty(name);
                if (index >= 0) {
                    const auto property = metaObject->property(index);
                    if (property.hasNotifySignal()) {
                        connect(item, property.notifySignal(), this, slot);
                    }
                }
            }
            connect(d->flickable, &QQuickItem::widthChanged, this, &ViewController::flickableWidthChanged);
        }
        Q_EMIT flickableChanged();
    }
}

float ViewController::minimumZoom() const
{
    return d->minimumZoom;
}

void ViewController::setMinimumZoom(float newValue)
{
    if (newValue != d->minimumZoom) {
        d->minimumZoom = newValue;
        KoZoomMode::setMinimumZoom(newValue);
        Q_EMIT minimumZoomChanged();
    }
}

bool ViewController::minimumZoomFitsWidth() const
{
    return d->minimumZoomFitsWidth;
}

void ViewController::setMinimumZoomFitsWidth(bool newValue)
{
    if (newValue != d->minimumZoomFitsWidth) {
        d->minimumZoomFitsWidth = newValue;

        flickableWidthChanged();

        Q_EMIT minimumZoomFitsWidthChanged();
    }
}

float ViewController::zoom() const
{
    if (d->useZoomProxy && d->zoomProxy) {
        return d->zoom + d->zoomChange;
    }

    return d->zoom;
}

void ViewController::setZoom(float newZoom)
{
    newZoom = qBound(d->minimumZoom, newZoom, d->maximumZoom);
    if (newZoom != zoom()) {
        // The proxy is a snapshot of the flickable, so it needs one with a size
        if (d->useZoomProxy && d->view && d->flickable && d->flickable->width() >= 1 && d->flickable->height() >= 1) {
            if (!d->zoomProxy) {
                d->zoomProxy = new QImage{int(d->flickable->width()), int(d->flickable->height()), QImage::Format_ARGB32};

                QPainter p;
                p.begin(d->zoomProxy);
                d->view->paint(&p);
                p.end();

                d->view->setVisible(false);
            }

            if (d->zoomCenter.isNull()) {
                d->zoomCenter = QVector3D{float(d->flickable->width()) / 2.f, float(d->flickable->height()) / 2.f, 0.f};
            }
            d->zoomChange = newZoom - d->zoom;
            update();
            d->zoomTimer->start();
        } else {
            d->zoom = newZoom;

            if (d->view) {
                d->view->setZoom(d->zoom);
            }
        }

        Q_EMIT zoomChanged();
    }
}

float ViewController::maximumZoom() const
{
    return d->maximumZoom;
}

void ViewController::setMaximumZoom(float newValue)
{
    if (newValue != d->maximumZoom) {
        d->maximumZoom = newValue;
        KoZoomMode::setMaximumZoom(newValue);
        Q_EMIT maximumZoomChanged();
    }
}

bool ViewController::useZoomProxy() const
{
    void updateMinimumZoom();

    return d->useZoomProxy;
}

void ViewController::setUseZoomProxy(bool proxy)
{
    if (proxy != d->useZoomProxy) {
        d->useZoomProxy = proxy;

        if (!d->useZoomProxy && d->zoomProxy) {
            delete d->zoomProxy;
            d->zoomProxy = nullptr;
            update();
        }

        Q_EMIT useZoomProxyChanged();
    }
}

void ViewController::zoomAroundPoint(float amount, float x, float y)
{
    const float newZoom = qBound(d->minimumZoom, zoom() + amount, d->maximumZoom);
    if (newZoom == zoom()) {
        return;
    }

    d->zoomCenter = QVector3D{x, y, 0.f};
    setZoom(newZoom);
}

void ViewController::zoomToFitWidth(float width)
{
    if (width < 0.01f)
        return;

    if (d->zoom < 0.01f)
        return;

    if (d->documentSize.width() > 0.f && d->documentSize.width() < 2e6)
        setZoom(width / (d->documentSize.width() / d->zoom));
}

void ViewController::zoomToFit(float width, float height)
{
    if (width < 0.01f || height < 0.01f || d->zoom < 0.01f || d->documentSize.isEmpty())
        return;

    const float documentWidth = d->documentSize.width() / d->zoom;
    const float documentHeight = d->documentSize.height() / d->zoom;
    setZoom(qMin(width / documentWidth, height / documentHeight));
}

QSGNode *ViewController::updatePaintNode(QSGNode *node, QQuickItem::UpdatePaintNodeData *)
{
    if (!d->zoomProxy) {
        if (node) {
            delete node;
        }
        return nullptr;
    }

    auto root = static_cast<QSGTransformNode *>(node);
    if (!root) {
        root = new QSGTransformNode{};
    }

    const float scale = (d->zoom + d->zoomChange) / d->zoom;
    const QVector3D offset{d->flickable->property("contentX").toFloat(), d->flickable->property("contentY").toFloat(), 0.f};
    QMatrix4x4 itemToView;
    itemToView.translate(offset + d->zoomCenter * (1.f - scale));
    itemToView.scale(scale);
    root->setMatrix(itemToView);

    auto texNode = static_cast<QSGSimpleTextureNode *>(root->firstChild());
    if (!texNode) {
        texNode = new QSGSimpleTextureNode{};
        root->appendChildNode(texNode);
    }
    texNode->setRect(d->zoomProxy->rect());

    auto texture = window()->createTextureFromImage(*d->zoomProxy);
    if (texNode->texture()) {
        delete texNode->texture();
    }
    texNode->setTexture(texture);

    return root;
}

void ViewController::contentPositionChanged()
{
    if (!d->canvasController || d->ignoreFlickableChange)
        return;

    float newX = d->flickable->property("contentX").toFloat();
    float newY = d->flickable->property("contentY").toFloat();

    const QPoint delta = QPointF{newX, newY}.toPoint() - QPointF{d->lastX, d->lastY}.toPoint();
    d->ignoreOffsetChange = true;
    d->canvasController->pan(delta);
    d->ignoreOffsetChange = false;

    d->lastX = newX;
    d->lastY = newY;

    Q_EMIT d->view->document()->requestViewUpdate();
}

void ViewController::documentChanged()
{
    connect(d->view->document(), &Document::statusChanged, this, &ViewController::documentStatusChanged);
    connect(d->view->document(), &Document::documentSizeChanged, this, &ViewController::documentSizeChanged);
    documentStatusChanged();
    documentSizeChanged();
}

void ViewController::documentSizeChanged()
{
    if (d->view && d->view->document() && d->flickable) {
        if (!d->canvasController) {
            d->canvasController = d->view->document()->canvasController();
        }

        d->documentSize = d->view->document()->documentSize();
        // Limit the size of this item to always be at least the same size
        // as the flickable, since otherwise we can end up with situations
        // where children cannot interact, for example when using the
        // LinkArea as a child of this item.
        setWidth(qMax(d->flickable->width() - 1, d->documentSize.width()));
        setHeight(qMax(d->flickable->height() - 1, d->documentSize.height()));

        d->flickable->setProperty("contentWidth", width());
        d->flickable->setProperty("contentHeight", height());

        flickableWidthChanged();
    }
}

void ViewController::documentStatusChanged()
{
    if (d->view->document()->status() == DocumentStatus::Loaded) {
        d->canvasController = d->view->document()->canvasController();
        connect(d->canvasController->proxyObject, &KoCanvasControllerProxyObject::moveDocumentOffset, this, &ViewController::documentOffsetChanged);
    }
}

void ViewController::documentOffsetChanged(const QPoint &offset)
{
    if (d->ignoreOffsetChange || !d->flickable) {
        return;
    }

    d->ignoreFlickableChange = true;
    d->flickable->setProperty("contentX", offset.x());
    d->flickable->setProperty("contentY", offset.y());
    d->ignoreFlickableChange = false;

    d->lastX = offset.x();
    d->lastY = offset.y();

    QMetaObject::invokeMethod(d->flickable, "returnToBounds");
}

void ViewController::zoomTimeout()
{
    delete d->zoomProxy;
    d->zoomProxy = nullptr;

    const float newZoom = d->zoom + d->zoomChange;
    const float scale = newZoom / d->zoom;
    const QPointF oldOffset{d->flickable->property("contentX").toReal(), d->flickable->property("contentY").toReal()};
    const QPointF newOffset = oldOffset * scale + d->zoomCenter.toPointF() * (scale - 1.f);

    d->zoom = newZoom;
    d->ignoreOffsetChange = true;
    d->view->setZoom(newZoom);
    d->ignoreOffsetChange = false;

    // Zooming out can leave the document
    const qreal maximumX = qMax(0.0, d->flickable->property("contentWidth").toReal() - d->flickable->width());
    const qreal maximumY = qMax(0.0, d->flickable->property("contentHeight").toReal() - d->flickable->height());
    d->flickable->setProperty("contentX", qBound(0.0, newOffset.x(), maximumX));
    d->flickable->setProperty("contentY", qBound(0.0, newOffset.y(), maximumY));

    d->view->setVisible(true);
    d->zoomCenter = QVector3D{};
    update();
}

void ViewController::flickableWidthChanged()
{
    if (d->minimumZoomFitsWidth && d->flickable && d->documentSize.width() > 0.f) {
        setMinimumZoom(d->flickable->width() / (d->documentSize.width() / d->zoom));
        setZoom(d->zoom);
    }
}
