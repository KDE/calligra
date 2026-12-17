/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008, 2010 Jan Hambrecht <jaham@gmx.net>
 * SPDX-FileCopyrightText: 2010 Boudewijn Rempt <boud@kogmbh.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KarbonZoomController.h"

#include <KarbonCanvas.h>
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoCanvasResourceManager.h>
#include <KoSelection.h>
#include <KoShapeManager.h>
#include <KoZoomAction.h>
#include <KoZoomHandler.h>

#include <KActionCollection>
#include <KLocalizedString>

#include <math.h>

class KarbonZoomController::Private
{
public:
    Private()
        : canvasController(0)
        , canvas(0)
        , zoomHandler(0)
        , action(0)
        , fitMargin(25)
    {
    }

    ~Private()
    {
        delete action;
    }

    KoCanvasController *canvasController;
    KarbonCanvas *canvas;
    KoZoomHandler *zoomHandler;
    KoZoomAction *action;
    QSizeF pageSize;
    int fitMargin;
};

KarbonZoomController::KarbonZoomController(KoCanvasController *controller, KActionCollection *actionCollection, QObject *parent)
    : QObject(parent)
    , d(new Private())
{
    d->canvasController = controller;

    d->action = new KoZoomAction(KoZoomMode::ZOOM_WIDTH | KoZoomMode::ZOOM_PAGE, i18n("Zoom"), this);
    d->action->setSpecialButtons(KoZoomAction::ZoomToSelection | KoZoomAction::ZoomToAll);
    connect(d->action, &KoZoomAction::zoomChanged, this, qOverload<KoZoomMode::Mode, qreal>(&KarbonZoomController::setZoom));
    connect(d->action, &KoZoomAction::zoomedToSelection, this, &KarbonZoomController::zoomedToSelection);
    connect(d->action, &KoZoomAction::zoomedToAll, this, &KarbonZoomController::zoomedToAll);

    actionCollection->addAction("view_zoom", d->action);
    actionCollection->addAction(KStandardAction::ZoomIn, "zoom_in", this, &KarbonZoomController::zoomInRelative);
    actionCollection->addAction(KStandardAction::ZoomOut, "zoom_out", this, &KarbonZoomController::zoomOutRelative);

    d->canvas = dynamic_cast<KarbonCanvas *>(d->canvasController->canvas());
    d->zoomHandler = dynamic_cast<KoZoomHandler *>(const_cast<KoViewConverter *>(d->canvas->viewConverter()));

    connect(d->canvasController->proxyObject, &KoCanvasControllerProxyObject::sizeChanged, this, &KarbonZoomController::setAvailableSize);
    connect(d->canvasController->proxyObject, &KoCanvasControllerProxyObject::zoomRelative, this, &KarbonZoomController::requestZoomRelative);
    connect(d->canvasController->proxyObject, &KoCanvasControllerProxyObject::moveDocumentOffset, d->canvas, &KarbonCanvas::setDocumentOffset);

    connect(d->canvas->resourceManager(), &KoCanvasResourceManager::canvasResourceChanged, this, &KarbonZoomController::canvasResourceChanged);
}

KarbonZoomController::~KarbonZoomController()
{
    delete d;
}

KoZoomAction *KarbonZoomController::zoomAction() const
{
    return d->action;
}

void KarbonZoomController::setZoomMode(KoZoomMode::Mode mode)
{
    setZoom(mode, 1.0);
}

void KarbonZoomController::setZoom(KoZoomMode::Mode mode, qreal zoom)
{
    setZoom(mode, zoom, d->canvasController->preferredCenter());
}

void KarbonZoomController::setZoom(KoZoomMode::Mode mode, qreal zoom, const QPointF &stillPoint)
{
    if (d->zoomHandler->zoomMode() == mode && d->zoomHandler->zoom() == zoom)
        return; // no change

    qreal oldEffectiveZoom = d->action->effectiveZoom();

    d->zoomHandler->setZoomMode(mode);

    if (mode == KoZoomMode::ZOOM_CONSTANT) {
        if (zoom == 0.0)
            return;
        d->action->setZoom(zoom);
    } else if (mode == KoZoomMode::ZOOM_WIDTH) {
        zoom = (d->canvasController->viewportSize().width() - 2 * d->fitMargin) / (d->zoomHandler->resolutionX() * d->pageSize.width());
        d->action->setSelectedZoomMode(mode);
        d->action->setEffectiveZoom(zoom);
    } else if (mode == KoZoomMode::ZOOM_PAGE) {
        zoom = (d->canvasController->viewportSize().width() - 2 * d->fitMargin) / (d->zoomHandler->resolutionX() * d->pageSize.width());
        zoom = qMin(zoom, (d->canvasController->viewportSize().height() - 2 * d->fitMargin) / (d->zoomHandler->resolutionY() * d->pageSize.height()));

        d->action->setSelectedZoomMode(mode);
        d->action->setEffectiveZoom(zoom);
    }

    d->zoomHandler->setZoom(zoom);

    // Tell the canvasController that the zoom has changed
    // Actually canvasController doesn't know about zoom, but the document in pixels
    // has change as a result of the zoom change
    QRectF documentRect = d->canvas->documentViewRect();
    QSizeF viewSize = d->zoomHandler->documentToView(documentRect).size();
    d->canvasController->updateDocumentSize(QSize(qRound(viewSize.width()), qRound(viewSize.height())), true);

    d->canvas->adjustOrigin();

    // Finally ask the canvasController to recenter
    QPointF documentCenter;
    if (mode == KoZoomMode::ZOOM_CONSTANT) {
        KoSelection *selection = d->canvas->shapeManager()->selection();
        if (selection->count()) {
            QPointF docCenter = selection->boundingRect().center();
            documentCenter = d->canvas->documentOrigin() + d->zoomHandler->documentToView(docCenter);
        } else {
            qreal zoomCoeff = d->action->effectiveZoom() / oldEffectiveZoom;
            QPointF oldCenter = d->canvasController->preferredCenter();
            documentCenter = stillPoint * zoomCoeff - (stillPoint - 1.0 / zoomCoeff * oldCenter);
        }
    } else {
        // center the page rect when change the zoom mode to ZOOM_PAGE or ZOOM_WIDTH
        QRectF pageRect(-documentRect.topLeft(), d->pageSize);
        documentCenter = d->zoomHandler->documentToView(pageRect.center());
    }
    d->canvasController->setPreferredCenter(documentCenter);
    d->canvas->update();
}

void KarbonZoomController::setAvailableSize()
{
    if (d->zoomHandler->zoomMode() == KoZoomMode::ZOOM_WIDTH)
        setZoom(KoZoomMode::ZOOM_WIDTH, -1);
    if (d->zoomHandler->zoomMode() == KoZoomMode::ZOOM_PAGE)
        setZoom(KoZoomMode::ZOOM_PAGE, -1);
}

void KarbonZoomController::requestZoomRelative(const qreal factor, const QPointF &stillPoint)
{
    qreal zoom = d->zoomHandler->zoom();
    setZoom(KoZoomMode::ZOOM_CONSTANT, factor * zoom, stillPoint);
}

void KarbonZoomController::requestZoomBy(const qreal factor)
{
    qreal zoom = d->zoomHandler->zoom();
    setZoom(KoZoomMode::ZOOM_CONSTANT, factor * zoom);
}

void KarbonZoomController::setPageSize(const QSizeF &pageSize)
{
    if (d->pageSize == pageSize)
        return;
    d->pageSize = pageSize;

    if (d->zoomHandler->zoomMode() == KoZoomMode::ZOOM_WIDTH)
        setZoom(KoZoomMode::ZOOM_WIDTH, -1);
    if (d->zoomHandler->zoomMode() == KoZoomMode::ZOOM_PAGE)
        setZoom(KoZoomMode::ZOOM_PAGE, -1);
}

void KarbonZoomController::canvasResourceChanged(int key, const QVariant &value)
{
    if (key == KoCanvasResourceManager::PageSize) {
        setPageSize(value.toSizeF());

        // Tell the canvasController that the document in pixels
        // has changed as a result of the page layout change
        QRectF documentRect = d->canvas->documentViewRect();
        QSizeF viewSize = d->zoomHandler->documentToView(documentRect).size();
        d->canvasController->updateDocumentSize(QSize(qRound(viewSize.width()), qRound(viewSize.height())), true);
        d->canvas->adjustOrigin();
        d->canvas->update();
    }
}

void KarbonZoomController::zoomInRelative()
{
    requestZoomBy(sqrt(2.0));
}

void KarbonZoomController::zoomOutRelative()
{
    requestZoomBy(sqrt(0.5));
}
