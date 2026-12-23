/*
    SPDX-FileCopyrightText: 2012 Dan Leinir Turthra Jensen <admin@leinir.dk>
    SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ToolManager.h"

#include <KWCanvasBase.h>
#include <KWDocument.h>
#include <KWViewMode.h>
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoSelection.h>
#include <KoShape.h>
#include <KoShapeManager.h>
#include <KoToolManager.h>
#include <KoViewConverter.h>
#include <frames/KWTextFrameSet.h>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

namespace
{
constexpr auto textToolId = "TextToolFactory_ID"_L1;
constexpr auto shapeToolId = "InteractionTool"_L1;

KoCanvasBase *activeCanvas()
{
    auto *controller = KoToolManager::instance()->activeCanvasController();
    return controller ? controller->canvas() : nullptr;
}

// Nothing when the canvas does not show a text document
std::optional<QPointF> viewToDocument(KoCanvasBase *canvas, const QPointF &position)
{
    auto *words = dynamic_cast<KWCanvasBase *>(canvas);
    if (!words || !words->viewMode()) {
        return std::nullopt;
    }
    return words->viewMode()->viewToDocument(position + words->documentOffset(), canvas->viewConverter());
}
}

ToolManager::ToolManager(QObject *parent)
    : QObject(parent)
{
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this, [this]() {
        const QString toolId = KoToolManager::instance()->activeToolId();
        if (toolId != m_currentToolId) {
            m_currentToolId = toolId;
            Q_EMIT currentToolChanged();
        }
    });
}

QString ToolManager::currentToolId() const
{
    return m_currentToolId;
}

void ToolManager::requestToolChange(const QString &toolId)
{
    KoToolManager::instance()->switchToolRequested(toolId);
}

bool ToolManager::startEditingPage(QObject *document, int pageNumber)
{
    auto *words = qobject_cast<KWDocument *>(document);
    auto *frames = words ? words->mainFrameSet() : nullptr;
    auto *controller = KoToolManager::instance()->activeCanvasController();
    auto *canvas = controller ? controller->canvas() : nullptr;
    if (!frames || !canvas || frames->shapes().isEmpty()) {
        return false;
    }

    const auto &shapes = frames->shapes();
    const auto frame = std::find_if(shapes.cbegin(), shapes.cend(), [words, pageNumber](const KoShape *shape) {
        return words->pageManager()->pageNumber(shape) == pageNumber;
    });
    auto *selection = canvas->shapeManager()->selection();
    selection->deselectAll();
    selection->select(frame != shapes.cend() ? *frame : shapes.first());

    requestToolChange(textToolId);
    return KoToolManager::instance()->activeToolId() == textToolId;
}

bool ToolManager::isOnSelectedShape(const QPointF &position) const
{
    auto *canvas = activeCanvas();
    const auto point = viewToDocument(canvas, position);
    if (!point || m_currentToolId == textToolId) {
        return false;
    }

    const auto *selection = canvas->shapeManager()->selection();
    if (selection->count() == 0) {
        return false;
    }
    // The handles reach out of the shape
    const qreal margin = canvas->viewConverter()->viewToDocumentX(12);
    return selection->boundingRect().adjusted(-margin, -margin, margin, margin).contains(*point);
}

void ToolManager::selectToolAt(const QPointF &position)
{
    auto *canvas = activeCanvas();
    const auto point = viewToDocument(canvas, position);
    if (!point || isOnSelectedShape(position)) {
        return;
    }

    KoShape *shape = canvas->shapeManager()->shapeAt(*point);
    if (!shape) {
        return;
    }

    const bool isText = shape->shapeId() == "TextShapeID"_L1;
    if (isText == (m_currentToolId == textToolId)) {
        return;
    }
    auto *selection = canvas->shapeManager()->selection();
    selection->deselectAll();
    selection->select(shape);
    requestToolChange(isText ? textToolId : shapeToolId);
}
