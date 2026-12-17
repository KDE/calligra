/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "../Renderer3D.h"

#include <QImage>
#include <QPainter>
#include <QTest>

class TestRenderer3D : public QObject
{
    Q_OBJECT

private:
    static QColor blue()
    {
        return QColor(0x72, 0x9f, 0xcf);
    }

    static Lighting3D frontLight()
    {
        Lighting3D lighting;
        lighting.ambient = Qt::black;
        lighting.lights.append({QVector3D(0, 0, 1), Qt::white});
        return lighting;
    }

    static QList<ProjectedFace3D> projectCube(const Camera3D &camera, const QRectF &viewport = QRectF(0, 0, 200, 100))
    {
        return Renderer3D::project(Geometry3D::cube({-1000, -1000, -1000}, {1000, 1000, 1000}), camera, frontLight(), viewport, {}, [](const Face3D &) {
            return blue();
        });
    }

private Q_SLOTS:
    void testViewMatrix()
    {
        Camera3D camera;
        camera.vrp = {0, 0, 10};
        const QMatrix4x4 view = Renderer3D::viewMatrix(camera);
        QCOMPARE(view.map(QVector3D(0, 0, 0)), QVector3D(0, 0, -10));
        QVERIFY(view.map(QVector3D(0, 1, 0)).y() > 0);
        QVERIFY(view.map(QVector3D(1, 0, 0)).x() > 0);

        // A camera on the x axis looking back at the origin.
        camera.vrp = {10, 0, 0};
        camera.vpn = {1, 0, 0};
        QCOMPARE(Renderer3D::viewMatrix(camera).map(QVector3D(0, 0, 0)), QVector3D(0, 0, -10));

        // An up vector parallel to the view direction must not break the matrix.
        camera.vup = {1, 0, 0};
        QVERIFY(!qIsNaN(Renderer3D::viewMatrix(camera).map(QVector3D(0, 0, 0)).z()));
    }

    void testShade()
    {
        const Lighting3D lighting = frontLight();
        QCOMPARE(Renderer3D::shade({0, 0, 1}, blue(), lighting), blue());
        QCOMPARE(Renderer3D::shade({0, 0, -1}, blue(), lighting), QColor(Qt::black));

        Lighting3D ambientOnly;
        ambientOnly.ambient = QColor(128, 128, 128);
        const QColor dimmed = Renderer3D::shade({0, 0, 1}, QColor(200, 100, 50), ambientOnly);
        QCOMPARE(dimmed.red(), 100);
        QCOMPARE(dimmed.green(), 50);

        Lighting3D bright = frontLight();
        bright.lights.append({QVector3D(0, 0, 1), Qt::white});
        QCOMPARE(Renderer3D::shade({0, 0, 1}, blue(), bright), QColor(0xe4, 0xff, 0xff));
    }

    void testFitsViewport()
    {
        Camera3D camera;
        camera.vrp = {3000, 2000, 5000};
        camera.vpn = camera.vrp;
        QRectF bounds;
        for (const ProjectedFace3D &face : projectCube(camera)) {
            bounds |= face.path.boundingRect();
        }
        QVERIFY(qAbs(bounds.left()) < 1e-6 && qAbs(bounds.top()) < 1e-6);
        QVERIFY(qAbs(bounds.right() - 200) < 1e-6 && qAbs(bounds.bottom() - 100) < 1e-6);
    }

    void testFitPoints()
    {
        // The box to fit is twice as large as the cube, so the cube covers the middle half.
        Camera3D camera;
        camera.vrp = {0, 0, 50000};
        camera.perspective = false;
        Box3D box;
        box.unite(QVector3D(-2000, -2000, -2000));
        box.unite(QVector3D(2000, 2000, 2000));
        const QList<ProjectedFace3D> faces = Renderer3D::project(Geometry3D::cube({-1000, -1000, -1000}, {1000, 1000, 1000}),
                                                                 camera,
                                                                 frontLight(),
                                                                 QRectF(0, 0, 100, 100),
                                                                 box.corners(),
                                                                 [](const Face3D &) {
                                                                     return blue();
                                                                 });
        QRectF bounds;
        for (const ProjectedFace3D &face : faces) {
            bounds |= face.path.boundingRect();
        }
        QVERIFY(qAbs(bounds.left() - 25) < 1e-6 && qAbs(bounds.right() - 75) < 1e-6);
        QVERIFY(qAbs(bounds.top() - 25) < 1e-6 && qAbs(bounds.bottom() - 75) < 1e-6);
    }

    void testBackToFront()
    {
        Camera3D camera;
        camera.vrp = {0, 0, 5000};
        const QList<ProjectedFace3D> faces = projectCube(camera);
        QCOMPARE(faces.size(), 6);
        for (qsizetype i = 1; i < faces.size(); ++i) {
            QVERIFY(faces[i - 1].depth <= faces[i].depth);
        }
        // The face looking at the camera is drawn last and fully lit.
        QCOMPARE(faces.last().color, blue());
        QCOMPARE(faces.first().color, QColor(Qt::black));
    }

    void testPerspective()
    {
        Camera3D camera;
        camera.vrp = {0, 0, 5000};
        const QList<ProjectedFace3D> perspective = projectCube(camera);
        // The front face is 4000 units from the camera, the back face 6000.
        const qreal ratio = perspective.last().path.boundingRect().width() / perspective.first().path.boundingRect().width();
        QVERIFY(qAbs(ratio - 1.5) < 1e-6);

        camera.perspective = false;
        const QList<ProjectedFace3D> parallel = projectCube(camera);
        QCOMPARE(parallel.last().path.boundingRect(), parallel.first().path.boundingRect());
    }

    void testCameraInsideScene()
    {
        Camera3D camera;
        camera.vrp = {0, 0, 10};
        for (const ProjectedFace3D &face : projectCube(camera)) {
            const QRectF rect = face.path.boundingRect();
            QVERIFY(qIsFinite(rect.width()) && qIsFinite(rect.height()));
        }
    }

    void testTwoSided()
    {
        Mesh3D mesh;
        mesh.addFace({{0, 0, 0}, {0, 1, 0}, {1, 1, 0}, {1, 0, 0}}); // facing away from the camera
        Camera3D camera;
        camera.vrp = {0, 0, 10};
        auto color = [](const Face3D &) {
            return QColor(Qt::white);
        };

        Lighting3D lighting = frontLight();
        QCOMPARE(Renderer3D::project(mesh, camera, lighting, QRectF(0, 0, 10, 10), {}, color).first().color, QColor(Qt::black));
        lighting.twoSided = true;
        QCOMPARE(Renderer3D::project(mesh, camera, lighting, QRectF(0, 0, 10, 10), {}, color).first().color, QColor(Qt::white));
    }

    void testPaint()
    {
        Camera3D camera;
        camera.vrp = {0, 0, 5000};
        const QList<ProjectedFace3D> faces = Renderer3D::project(Geometry3D::sphere({0, 0, 0}, {2000, 2000, 2000}, 24, 24),
                                                                 camera,
                                                                 frontLight(),
                                                                 QRectF(0, 0, 100, 100),
                                                                 {},
                                                                 [](const Face3D &) {
                                                                     return blue();
                                                                 });

        QImage image(100, 100, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        Renderer3D::paint(painter, faces, false);
        painter.end();

        QCOMPARE(image.pixelColor(1, 1).alpha(), 0);
        QCOMPARE(image.pixelColor(50, 50).alpha(), 255);
        // Lit from the front: the center is brighter than the rim.
        QVERIFY(image.pixelColor(50, 50).lightness() > image.pixelColor(50, 3).lightness());
    }
};

QTEST_MAIN(TestRenderer3D)
#include "TestRenderer3D.moc"
