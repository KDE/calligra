/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "Renderer3D.h"

#include <QPainter>
#include <QTransform>

#include <algorithm>

namespace
{
constexpr qreal NearLimit = 1e-6;

qreal channel(int base, qreal light)
{
    return qBound(0.0, base * light, 255.0);
}
}

QMatrix4x4 Renderer3D::viewMatrix(const Camera3D &camera)
{
    const QVector3D forward = camera.vpn.isNull() ? QVector3D(0, 0, 1) : camera.vpn.normalized();
    QVector3D up = camera.vup.isNull() ? QVector3D(0, 1, 0) : camera.vup.normalized();
    if (QVector3D::crossProduct(forward, up).length() < 1e-6) {
        up = qAbs(forward.y()) < 0.9 ? QVector3D(0, 1, 0) : QVector3D(1, 0, 0);
    }

    QMatrix4x4 view;
    view.lookAt(camera.vrp, camera.vrp - forward, up);
    return view;
}

QColor Renderer3D::shade(const QVector3D &normal, const QColor &base, const Lighting3D &lighting)
{
    qreal red = lighting.ambient.redF();
    qreal green = lighting.ambient.greenF();
    qreal blue = lighting.ambient.blueF();
    for (const Light3D &light : lighting.lights) {
        const qreal intensity = qMax(0.0f, QVector3D::dotProduct(normal, light.direction.normalized()));
        red += light.color.redF() * intensity;
        green += light.color.greenF() * intensity;
        blue += light.color.blueF() * intensity;
    }
    return QColor::fromRgbF(channel(base.red(), red) / 255, channel(base.green(), green) / 255, channel(base.blue(), blue) / 255, base.alphaF());
}

QList<ProjectedFace3D> Renderer3D::project(const Mesh3D &mesh,
                                           const Camera3D &camera,
                                           const Lighting3D &lighting,
                                           const QRectF &viewport,
                                           const QList<QVector3D> &fitPoints,
                                           const std::function<QColor(const Face3D &)> &baseColor)
{
    const QMatrix4x4 view = viewMatrix(camera);

    // Fall back to a parallel projection when the camera is inside the scene.
    bool perspective = camera.perspective;
    for (const QVector3D &point : fitPoints) {
        if (view.map(point).z() > -NearLimit) {
            perspective = false;
        }
    }
    for (const Face3D &face : mesh.faces) {
        for (const QList<QVector3D> &contour : face.contours) {
            for (const QVector3D &point : contour) {
                if (view.map(point).z() > -NearLimit) {
                    perspective = false;
                }
            }
        }
    }

    auto toPlane = [&](const QVector3D &point) {
        const QVector3D v = view.map(point);
        return perspective ? QPointF(v.x() / -v.z(), -v.y() / -v.z()) : QPointF(v.x(), -v.y());
    };

    QList<ProjectedFace3D> result;
    QRectF bounds;
    for (const Face3D &face : mesh.faces) {
        ProjectedFace3D projected;
        projected.path.setFillRule(Qt::OddEvenFill);
        for (const QList<QVector3D> &contour : face.contours) {
            QPolygonF polygon;
            for (const QVector3D &point : contour) {
                polygon.append(toPlane(point));
            }
            projected.path.addPolygon(polygon);
            projected.path.closeSubpath();
        }

        const QVector3D centroid = view.map(face.centroid());
        projected.depth = centroid.z();

        QVector3D normal = face.normal();
        if (lighting.twoSided) {
            const QVector3D viewNormal = view.mapVector(normal);
            const QVector3D towardsCamera = perspective ? -centroid : QVector3D(0, 0, 1);
            if (QVector3D::dotProduct(viewNormal, towardsCamera) < 0) {
                normal = -normal;
            }
        }
        projected.color = shade(normal, baseColor(face), lighting);

        if (fitPoints.isEmpty()) {
            bounds |= projected.path.boundingRect();
        }
        result.append(projected);
    }
    if (!fitPoints.isEmpty()) {
        QPolygonF projectedFitPoints;
        for (const QVector3D &point : fitPoints) {
            projectedFitPoints.append(toPlane(point));
        }
        bounds = projectedFitPoints.boundingRect();
    }

    if (bounds.width() <= 0) {
        bounds.setWidth(1);
    }
    if (bounds.height() <= 0) {
        bounds.setHeight(1);
    }

    QTransform fit;
    fit.translate(viewport.x(), viewport.y());
    fit.scale(viewport.width() / bounds.width(), viewport.height() / bounds.height());
    fit.translate(-bounds.x(), -bounds.y());
    for (ProjectedFace3D &face : result) {
        face.path = fit.map(face.path);
    }

    std::stable_sort(result.begin(), result.end(), [](const ProjectedFace3D &a, const ProjectedFace3D &b) {
        return a.depth < b.depth;
    });
    return result;
}

void Renderer3D::paint(QPainter &painter, const QList<ProjectedFace3D> &faces, bool wireframe)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    for (const ProjectedFace3D &face : faces) {
        if (wireframe) {
            painter.setPen(QPen(face.color.darker(), 0));
            painter.setBrush(Qt::NoBrush);
        } else {
            // A hairline in the fill color hides the seams between neighbouring faces.
            painter.setPen(QPen(face.color, 0));
            painter.setBrush(face.color);
        }
        painter.drawPath(face.path);
    }
    painter.restore();
}
