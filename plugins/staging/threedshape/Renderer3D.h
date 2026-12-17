/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include "Mesh3D.h"

#include <QColor>
#include <QPainterPath>

#include <functional>

class QPainter;

struct Camera3D {
    QVector3D vrp{0, 0, 1}; ///< Camera position.
    QVector3D vpn{0, 0, 1}; ///< Points from the scene towards the camera.
    QVector3D vup{0, 1, 0};
    bool perspective = true;
};

struct Light3D {
    QVector3D direction; ///< Points towards the light.
    QColor color = Qt::white;
};

struct Lighting3D {
    QColor ambient{0x66, 0x66, 0x66};
    QList<Light3D> lights;
    bool twoSided = false;
};

struct ProjectedFace3D {
    QPainterPath path;
    QColor color;
    qreal depth = 0; ///< View space z; more negative is farther away.
};

namespace Renderer3D
{
QMatrix4x4 viewMatrix(const Camera3D &camera);

/// Flat shading: the base color lit by the ambient light and the lights facing @p normal.
QColor shade(const QVector3D &normal, const QColor &base, const Lighting3D &lighting);

/// Projects the faces, scales them non-uniformly so the projection of @p fitPoints (or of the faces when empty)
/// matches @p viewport and sorts them back to front.
QList<ProjectedFace3D> project(const Mesh3D &mesh,
                               const Camera3D &camera,
                               const Lighting3D &lighting,
                               const QRectF &viewport,
                               const QList<QVector3D> &fitPoints,
                               const std::function<QColor(const Face3D &)> &baseColor);

void paint(QPainter &painter, const QList<ProjectedFace3D> &faces, bool wireframe);
}
