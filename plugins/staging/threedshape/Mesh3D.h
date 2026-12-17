/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QList>
#include <QMatrix4x4>
#include <QPolygonF>
#include <QVector3D>

class Object3D;

/// A planar polygon, counter-clockwise when seen from the side its normal points to.
/// The first contour is the outline, the following ones are holes (clockwise).
struct Face3D {
    QList<QList<QVector3D>> contours;
    const Object3D *object = nullptr;

    /// Area-weighted normal (Newell's method); its length is the face area.
    QVector3D areaVector() const;
    QVector3D normal() const;
    QVector3D centroid() const;
};

/// An axis-aligned box.
struct Box3D {
    QVector3D min;
    QVector3D max;
    bool empty = true;

    void unite(const QVector3D &point);
    void unite(const Box3D &other);
    QList<QVector3D> corners() const;
    /// The box around the transformed corners.
    Box3D transformed(const QMatrix4x4 &matrix) const;
};

struct Mesh3D {
    QList<Face3D> faces;

    void addFace(const QList<QVector3D> &outline, const QList<QList<QVector3D>> &holes = {});
    void append(const Mesh3D &other);
    void transform(const QMatrix4x4 &matrix);
    void setObject(const Object3D *object);

    Box3D bounds() const;

    /// Signed volume, positive when all normals point outwards. Only meaningful for closed meshes.
    qreal volume() const;
};

namespace Geometry3D
{
Mesh3D cube(const QVector3D &minEdge, const QVector3D &maxEdge);

/// @p size is the extent of the sphere, i.e. twice the radius along each axis.
Mesh3D sphere(const QVector3D &center, const QVector3D &size, int horizontalSegments, int verticalSegments);

/// Extrudes @p outline (in the z=0 plane) towards +z. The back at z=0 is scaled by @p backScale around the outline's center.
Mesh3D extrude(const QList<QPolygonF> &outline, qreal depth, qreal backScale, bool closeFront, bool closeBack);

/// Rotates @p profile (in the xy plane) around the y axis, from 0 to @p endAngle radians.
Mesh3D lathe(const QList<QPolygonF> &profile, int segments, qreal endAngle, bool closeFront, bool closeBack);

/// Flattens the svg:d path data into polygons.
QList<QPolygonF> polygonsFromSvgPath(const QString &pathData);
}
