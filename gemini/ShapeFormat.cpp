/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "ShapeFormat.h"

#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoColorBackground.h>
#include <KoProperties.h>
#include <KoSelection.h>
#include <KoShape.h>
#include <KoShapeBackgroundCommand.h>
#include <KoShapeController.h>
#include <KoShapeFactoryBase.h>
#include <KoShapeLayer.h>
#include <KoShapeManager.h>
#include <KoShapeRegistry.h>
#include <KoShapeReorderCommand.h>
#include <KoShapeShadow.h>
#include <KoShapeShadowCommand.h>
#include <KoShapeStroke.h>
#include <KoShapeStrokeCommand.h>
#include <KoShapeTransparencyCommand.h>
#include <KoToolManager.h>
#include <kundo2command.h>

#include <QImage>

ShapeFormat::ShapeFormat(QObject *parent)
    : QObject(parent)
{
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this, &ShapeFormat::setCanvasController);
    setCanvasController(KoToolManager::instance()->activeCanvasController());
}

ShapeFormat::~ShapeFormat() = default;

void ShapeFormat::setCanvasController(KoCanvasController *controller)
{
    KoCanvasBase *canvas = controller ? controller->canvas() : nullptr;
    KoShapeManager *shapeManager = canvas ? canvas->shapeManager() : nullptr;
    if (m_shapeManager == shapeManager) {
        return;
    }

    if (m_shapeManager) {
        disconnect(m_shapeManager, nullptr, this, nullptr);
    }
    m_canvas = canvas;
    m_shapeManager = shapeManager;
    if (m_shapeManager) {
        connect(m_shapeManager, &KoShapeManager::selectionChanged, this, &ShapeFormat::formatChanged);
        connect(m_shapeManager, &KoShapeManager::selectionContentChanged, this, &ShapeFormat::formatChanged);
        connect(m_shapeManager, &KoShapeManager::contentChanged, this, &ShapeFormat::formatChanged);
        connect(m_shapeManager, &QObject::destroyed, this, &ShapeFormat::formatChanged);
    }
    Q_EMIT formatChanged();
}

QList<KoShape *> ShapeFormat::selectedShapes() const
{
    if (!m_shapeManager) {
        return {};
    }
    return m_shapeManager->selection()->selectedShapes(KoFlake::TopLevelSelection);
}

KoShape *ShapeFormat::firstShape() const
{
    const QList<KoShape *> shapes = selectedShapes();
    return shapes.isEmpty() ? nullptr : shapes.first();
}

void ShapeFormat::addCommand(KUndo2Command *command)
{
    if (m_canvas && command) {
        m_canvas->addCommand(command);
        Q_EMIT formatChanged();
    } else {
        delete command;
    }
}

bool ShapeFormat::hasSelection() const
{
    return firstShape();
}

qreal ShapeFormat::opacity() const
{
    const KoShape *shape = firstShape();
    return shape ? 1.0 - shape->transparency() : 1.0;
}

void ShapeFormat::setOpacity(qreal opacity)
{
    const QList<KoShape *> shapes = selectedShapes();
    if (shapes.isEmpty() || qFuzzyCompare(opacity, this->opacity())) {
        return;
    }
    addCommand(new KoShapeTransparencyCommand(shapes, 1.0 - opacity));
}

bool ShapeFormat::shadow() const
{
    const KoShape *shape = firstShape();
    return shape && shape->shadow() && shape->shadow()->isVisible();
}

void ShapeFormat::setShadow(bool shadow)
{
    const QList<KoShape *> shapes = selectedShapes();
    if (shapes.isEmpty() || shadow == this->shadow()) {
        return;
    }

    KoShapeShadow *newShadow = nullptr;
    if (shadow) {
        newShadow = new KoShapeShadow;
        newShadow->setOffset(QPointF(4, 4));
        newShadow->setBlur(4);
        newShadow->setColor(QColor(0, 0, 0, 128));
    }
    addCommand(new KoShapeShadowCommand(shapes, newShadow));
}

QColor ShapeFormat::fillColor() const
{
    const KoShape *shape = firstShape();
    if (!shape) {
        return {};
    }
    const auto background = shape->background().dynamicCast<KoColorBackground>();
    return background ? background->color() : QColor();
}

void ShapeFormat::setFillColor(const QColor &color)
{
    const QList<KoShape *> shapes = selectedShapes();
    if (shapes.isEmpty()) {
        return;
    }
    QSharedPointer<KoShapeBackground> fill;
    if (color.isValid()) {
        fill.reset(new KoColorBackground(color));
    }
    addCommand(new KoShapeBackgroundCommand(shapes, fill));
}

QColor ShapeFormat::strokeColor() const
{
    const KoShape *shape = firstShape();
    const auto stroke = shape ? dynamic_cast<const KoShapeStroke *>(shape->stroke()) : nullptr;
    return stroke ? stroke->color() : QColor();
}

void ShapeFormat::setStrokeColor(const QColor &color)
{
    const QList<KoShape *> shapes = selectedShapes();
    if (shapes.isEmpty()) {
        return;
    }

    KoShapeStroke *newStroke = nullptr;
    if (color.isValid()) {
        const auto stroke = dynamic_cast<const KoShapeStroke *>(shapes.first()->stroke());
        newStroke = stroke ? new KoShapeStroke(*stroke) : new KoShapeStroke(1.0);
        newStroke->setColor(color);
    }
    addCommand(new KoShapeStrokeCommand(shapes, newStroke));
}

void ShapeFormat::removeFill()
{
    setFillColor(QColor());
}

void ShapeFormat::removeStroke()
{
    setStrokeColor(QColor());
}

void ShapeFormat::reorder(int moveType)
{
    const QList<KoShape *> shapes = selectedShapes();
    if (shapes.isEmpty()) {
        return;
    }
    addCommand(KoShapeReorderCommand::createCommand(shapes, m_shapeManager, KoShapeReorderCommand::MoveShapeType(moveType)));
}

void ShapeFormat::bringToFront()
{
    reorder(KoShapeReorderCommand::BringToFront);
}

void ShapeFormat::raise()
{
    reorder(KoShapeReorderCommand::RaiseShape);
}

void ShapeFormat::lower()
{
    reorder(KoShapeReorderCommand::LowerShape);
}

void ShapeFormat::sendToBack()
{
    reorder(KoShapeReorderCommand::SendToBack);
}

void ShapeFormat::deleteSelection()
{
    const QList<KoShape *> shapes = selectedShapes();
    if (shapes.isEmpty()) {
        return;
    }
    addCommand(m_canvas->shapeController()->removeShapes(shapes));
}

bool ShapeFormat::canInsertImage() const
{
    return m_shapeManager && m_shapeManager->selection()->activeLayer() && KoShapeRegistry::instance()->value(QStringLiteral("PictureShape"));
}

bool ShapeFormat::insertImage(const QUrl &url)
{
    if (!canInsertImage()) {
        return false;
    }

    const QImage image(url.toLocalFile());
    if (image.isNull()) {
        return false;
    }

    KoProperties properties;
    properties.setProperty(QStringLiteral("qimage"), image);
    KoShapeFactoryBase *factory = KoShapeRegistry::instance()->value(QStringLiteral("PictureShape"));
    KoShape *shape = factory->createShape(&properties, m_canvas->shapeController()->resourceManager());
    if (!shape) {
        return false;
    }

    KoShapeLayer *layer = m_shapeManager->selection()->activeLayer();
    const QSizeF pageSize = layer->parent() ? layer->parent()->size() : layer->size();

    // Fit large images in half of the page
    QSizeF size = shape->size();
    if (!pageSize.isEmpty() && (size.width() > pageSize.width() / 2 || size.height() > pageSize.height() / 2)) {
        size.scale(pageSize / 2, Qt::KeepAspectRatio);
        shape->setSize(size);
    }
    shape->setPosition(QPointF((pageSize.width() - size.width()) / 2, (pageSize.height() - size.height()) / 2));
    shape->setParent(layer);

    auto command = new KUndo2Command(kundo2_i18n("Insert Image"));
    m_canvas->shapeController()->addShapeDirect(shape, command);
    addCommand(command);

    m_shapeManager->selection()->deselectAll();
    m_shapeManager->selection()->select(shape);
    return true;
}
