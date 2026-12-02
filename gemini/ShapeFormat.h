/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QColor>
#include <QObject>
#include <QPointer>
#include <QUrl>
#include <qqmlregistration.h>

class KoCanvasBase;
class KoCanvasController;
class KoShape;
class KoShapeManager;
class KUndo2Command;

/**
 * Formatting of the selected shapes in the active canvas, and actions to change it.
 */
class ShapeFormat : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY formatChanged)
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity NOTIFY formatChanged)
    Q_PROPERTY(bool shadow READ shadow WRITE setShadow NOTIFY formatChanged)
    Q_PROPERTY(QColor fillColor READ fillColor WRITE setFillColor NOTIFY formatChanged)
    Q_PROPERTY(QColor strokeColor READ strokeColor WRITE setStrokeColor NOTIFY formatChanged)
    Q_PROPERTY(bool canInsertImage READ canInsertImage NOTIFY formatChanged)

public:
    explicit ShapeFormat(QObject *parent = nullptr);
    ~ShapeFormat() override;

    bool hasSelection() const;

    qreal opacity() const;
    void setOpacity(qreal opacity);

    bool shadow() const;
    void setShadow(bool shadow);

    /// Invalid when the shape has no plain color fill
    QColor fillColor() const;
    void setFillColor(const QColor &color);

    /// Invalid when the shape has no outline
    QColor strokeColor() const;
    void setStrokeColor(const QColor &color);

    Q_INVOKABLE void removeFill();
    Q_INVOKABLE void removeStroke();

    Q_INVOKABLE void bringToFront();
    Q_INVOKABLE void raise();
    Q_INVOKABLE void lower();
    Q_INVOKABLE void sendToBack();
    Q_INVOKABLE void deleteSelection();

    /// Add the image at @p url to the active layer, centered on its page
    Q_INVOKABLE bool insertImage(const QUrl &url);
    bool canInsertImage() const;

Q_SIGNALS:
    void formatChanged();

private:
    void setCanvasController(KoCanvasController *controller);
    void reorder(int moveType);
    void addCommand(KUndo2Command *command);
    QList<KoShape *> selectedShapes() const;
    KoShape *firstShape() const;

    KoCanvasBase *m_canvas = nullptr;
    QPointer<KoShapeManager> m_shapeManager;
};
