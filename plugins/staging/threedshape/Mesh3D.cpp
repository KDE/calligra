/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "Mesh3D.h"

#include <KoPathShape.h>
#include <KoPathShapeLoader.h>

#include <QPainterPath>
#include <QtMath>

namespace
{
QVector3D newell(const QList<QVector3D> &contour)
{
    QVector3D sum;
    for (qsizetype i = 0; i < contour.size(); ++i) {
        sum += QVector3D::crossProduct(contour[i], contour[(i + 1) % contour.size()]);
    }
    return sum / 2;
}

QList<QVector3D> withoutDuplicates(const QList<QVector3D> &points)
{
    QList<QVector3D> result;
    for (const QVector3D &point : points) {
        if (result.isEmpty() || !qFuzzyCompare(result.last(), point)) {
            result.append(point);
        }
    }
    while (result.size() > 1 && qFuzzyCompare(result.first(), result.last())) {
        result.removeLast();
    }
    return result;
}

QList<QVector3D> reversed(QList<QVector3D> points)
{
    std::reverse(points.begin(), points.end());
    return points;
}

QList<QVector3D> to3D(const QPolygonF &polygon, qreal z)
{
    QList<QVector3D> points;
    points.reserve(polygon.size());
    for (const QPointF &point : polygon) {
        points.append(QVector3D(point.x(), point.y(), z));
    }
    return points;
}

qreal signedArea(const QPolygonF &polygon)
{
    qreal area = 0;
    for (qsizetype i = 0; i < polygon.size(); ++i) {
        const QPointF &a = polygon[i];
        const QPointF &b = polygon[(i + 1) % polygon.size()];
        area += a.x() * b.y() - b.x() * a.y();
    }
    return area / 2;
}

bool isClosed(const QPolygonF &polygon)
{
    return polygon.size() > 2 && polygon.isClosed();
}

/// Drops the repeated end point and orients outlines counter-clockwise and holes clockwise.
QList<QPolygonF> normalizedContours(const QList<QPolygonF> &polygons)
{
    QList<QPolygonF> contours;
    for (QPolygonF polygon : polygons) {
        if (polygon.size() > 1 && polygon.isClosed()) {
            polygon.removeLast();
        }
        if (polygon.size() > 2) {
            contours.append(polygon);
        }
    }

    QList<std::pair<int, QPolygonF>> byDepth;
    for (const QPolygonF &contour : std::as_const(contours)) {
        int depth = 0;
        for (const QPolygonF &other : std::as_const(contours)) {
            if (&other != &contour && other.containsPoint(contour.first(), Qt::OddEvenFill)) {
                ++depth;
            }
        }
        QPolygonF oriented = contour;
        const bool hole = depth % 2;
        if ((signedArea(oriented) < 0) != hole) {
            std::reverse(oriented.begin(), oriented.end());
        }
        byDepth.append({depth, oriented});
    }
    std::stable_sort(byDepth.begin(), byDepth.end(), [](const auto &a, const auto &b) {
        return a.first < b.first;
    });

    QList<QPolygonF> result;
    for (const auto &entry : std::as_const(byDepth)) {
        result.append(entry.second);
    }
    return result;
}

void addContoursFace(Mesh3D &mesh, const QList<QList<QVector3D>> &contours)
{
    if (!contours.isEmpty()) {
        mesh.addFace(contours.first(), contours.mid(1));
    }
}
}

QVector3D Face3D::areaVector() const
{
    QVector3D sum;
    for (const QList<QVector3D> &contour : contours) {
        sum += newell(contour);
    }
    return sum;
}

QVector3D Face3D::normal() const
{
    return areaVector().normalized();
}

QVector3D Face3D::centroid() const
{
    QVector3D sum;
    if (contours.isEmpty() || contours.first().isEmpty()) {
        return sum;
    }
    for (const QVector3D &point : contours.first()) {
        sum += point;
    }
    return sum / contours.first().size();
}

void Box3D::unite(const QVector3D &point)
{
    if (empty) {
        min = max = point;
        empty = false;
        return;
    }
    min = QVector3D(qMin(min.x(), point.x()), qMin(min.y(), point.y()), qMin(min.z(), point.z()));
    max = QVector3D(qMax(max.x(), point.x()), qMax(max.y(), point.y()), qMax(max.z(), point.z()));
}

void Box3D::unite(const Box3D &other)
{
    if (!other.empty) {
        unite(other.min);
        unite(other.max);
    }
}

QList<QVector3D> Box3D::corners() const
{
    if (empty) {
        return {};
    }
    QList<QVector3D> result;
    for (int i = 0; i < 8; ++i) {
        result.append(QVector3D(i & 1 ? max.x() : min.x(), i & 2 ? max.y() : min.y(), i & 4 ? max.z() : min.z()));
    }
    return result;
}

Box3D Box3D::transformed(const QMatrix4x4 &matrix) const
{
    Box3D result;
    const QList<QVector3D> points = corners();
    for (const QVector3D &corner : points) {
        result.unite(matrix.map(corner));
    }
    return result;
}

Box3D Mesh3D::bounds() const
{
    Box3D box;
    for (const Face3D &face : faces) {
        for (const QList<QVector3D> &contour : face.contours) {
            for (const QVector3D &point : contour) {
                box.unite(point);
            }
        }
    }
    return box;
}

void Mesh3D::addFace(const QList<QVector3D> &outline, const QList<QList<QVector3D>> &holes)
{
    Face3D face;
    const QList<QVector3D> cleanOutline = withoutDuplicates(outline);
    if (cleanOutline.size() < 3) {
        return;
    }
    face.contours.append(cleanOutline);
    for (const QList<QVector3D> &hole : holes) {
        const QList<QVector3D> cleanHole = withoutDuplicates(hole);
        if (cleanHole.size() >= 3) {
            face.contours.append(cleanHole);
        }
    }
    faces.append(face);
}

void Mesh3D::append(const Mesh3D &other)
{
    faces.append(other.faces);
}

void Mesh3D::transform(const QMatrix4x4 &matrix)
{
    for (Face3D &face : faces) {
        for (QList<QVector3D> &contour : face.contours) {
            for (QVector3D &point : contour) {
                point = matrix.map(point);
            }
        }
    }
}

void Mesh3D::setObject(const Object3D *object)
{
    for (Face3D &face : faces) {
        face.object = object;
    }
}

qreal Mesh3D::volume() const
{
    qreal sum = 0;
    for (const Face3D &face : faces) {
        sum += QVector3D::dotProduct(face.contours.first().first(), face.areaVector());
    }
    return sum / 3;
}

Mesh3D Geometry3D::cube(const QVector3D &minEdge, const QVector3D &maxEdge)
{
    const float x0 = minEdge.x(), y0 = minEdge.y(), z0 = minEdge.z();
    const float x1 = maxEdge.x(), y1 = maxEdge.y(), z1 = maxEdge.z();

    Mesh3D mesh;
    mesh.addFace({{x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}});
    mesh.addFace({{x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1}});
    mesh.addFace({{x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}});
    mesh.addFace({{x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}});
    mesh.addFace({{x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {x1, y0, z0}});
    mesh.addFace({{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}});
    return mesh;
}

Mesh3D Geometry3D::sphere(const QVector3D &center, const QVector3D &size, int horizontalSegments, int verticalSegments)
{
    horizontalSegments = qMax(3, horizontalSegments);
    verticalSegments = qMax(2, verticalSegments);
    const QVector3D radius = size / 2;

    auto point = [&](int band, int segment) {
        const qreal latitude = -M_PI_2 + M_PI * band / verticalSegments;
        const qreal longitude = 2 * M_PI * segment / horizontalSegments;
        return center + QVector3D(qCos(latitude) * qCos(longitude) * radius.x(), qSin(latitude) * radius.y(), -qCos(latitude) * qSin(longitude) * radius.z());
    };

    Mesh3D mesh;
    for (int band = 0; band < verticalSegments; ++band) {
        for (int segment = 0; segment < horizontalSegments; ++segment) {
            mesh.addFace({point(band, segment), point(band, segment + 1), point(band + 1, segment + 1), point(band + 1, segment)});
        }
    }
    return mesh;
}

Mesh3D Geometry3D::extrude(const QList<QPolygonF> &outline, qreal depth, qreal backScale, bool closeFront, bool closeBack)
{
    Mesh3D mesh;
    const QList<QPolygonF> contours = normalizedContours(outline);
    if (contours.isEmpty()) {
        return mesh;
    }

    QRectF bounds;
    for (const QPolygonF &contour : contours) {
        bounds |= contour.boundingRect();
    }
    const QPointF center = bounds.center();

    QList<QList<QVector3D>> backContours;
    QList<QList<QVector3D>> frontContours;
    for (const QPolygonF &contour : contours) {
        QPolygonF back;
        for (const QPointF &point : contour) {
            back.append(center + (point - center) * backScale);
        }
        backContours.append(to3D(back, 0));
        frontContours.append(to3D(contour, depth));
    }

    for (qsizetype c = 0; c < contours.size(); ++c) {
        const QList<QVector3D> &back = backContours[c];
        const QList<QVector3D> &front = frontContours[c];
        for (qsizetype i = 0; i < back.size(); ++i) {
            const qsizetype next = (i + 1) % back.size();
            mesh.addFace({back[i], back[next], front[next], front[i]});
        }
    }

    if (closeFront) {
        addContoursFace(mesh, frontContours);
    }
    if (closeBack) {
        QList<QList<QVector3D>> reversedBack;
        for (const QList<QVector3D> &contour : std::as_const(backContours)) {
            reversedBack.append(reversed(contour));
        }
        addContoursFace(mesh, reversedBack);
    }
    return mesh;
}

Mesh3D Geometry3D::lathe(const QList<QPolygonF> &profile, int segments, qreal endAngle, bool closeFront, bool closeBack)
{
    Mesh3D mesh;
    segments = qMax(3, segments);
    const bool fullTurn = qAbs(endAngle) >= 2 * M_PI - 1e-6;

    auto rotated = [](const QPointF &point, qreal angle) {
        return QVector3D(point.x() * qCos(angle), point.y(), -point.x() * qSin(angle));
    };

    for (QPolygonF polygon : profile) {
        const bool closed = isClosed(polygon);
        if (closed) {
            polygon.removeLast();
            if (signedArea(polygon) < 0) {
                std::reverse(polygon.begin(), polygon.end());
            }
        }
        if (polygon.size() < 2) {
            continue;
        }

        const qsizetype edges = closed ? polygon.size() : polygon.size() - 1;
        for (int s = 0; s < segments; ++s) {
            const qreal a0 = endAngle * s / segments;
            const qreal a1 = endAngle * (s + 1) / segments;
            for (qsizetype i = 0; i < edges; ++i) {
                const QPointF &p = polygon[i];
                const QPointF &q = polygon[(i + 1) % polygon.size()];
                mesh.addFace({rotated(p, a0), rotated(p, a1), rotated(q, a1), rotated(q, a0)});
            }
        }

        if (closed && !fullTurn) {
            QList<QVector3D> start;
            QList<QVector3D> end;
            for (const QPointF &point : std::as_const(polygon)) {
                start.append(rotated(point, 0));
                end.append(rotated(point, endAngle));
            }
            if (closeBack) {
                mesh.addFace(start);
            }
            if (closeFront) {
                mesh.addFace(reversed(end));
            }
        }
    }
    return mesh;
}

QList<QPolygonF> Geometry3D::polygonsFromSvgPath(const QString &pathData)
{
    KoPathShape path;
    KoPathShapeLoader loader(&path);
    loader.parseSvg(pathData, true);
    return path.outline().toSubpathPolygons();
}
