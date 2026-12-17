/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "../Mesh3D.h"
#include "../utils.h"

#include <QTest>
#include <QtMath>

using namespace Qt::StringLiterals;

class TestGeometry3D : public QObject
{
    Q_OBJECT

private:
    static bool fuzzyEqual(const QVector3D &a, const QVector3D &b)
    {
        return (a - b).length() < 1e-4;
    }

    static void verifyOutwardNormals(const Mesh3D &mesh, const QVector3D &center)
    {
        for (const Face3D &face : mesh.faces) {
            QVERIFY(QVector3D::dotProduct(face.normal(), face.centroid() - center) > 0);
        }
    }

    static QPolygonF rectangle(qreal x0, qreal y0, qreal x1, qreal y1)
    {
        return QPolygonF({{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}, {x0, y0}});
    }

private Q_SLOTS:
    void testTransform_data()
    {
        QTest::addColumn<QString>("transform");
        QTest::addColumn<QVector3D>("input");
        QTest::addColumn<QVector3D>("expected");

        QTest::newRow("empty") << QString() << QVector3D(1, 2, 3) << QVector3D(1, 2, 3);
        QTest::newRow("translate") << u"translate(1 2 3)"_s << QVector3D(0, 0, 0) << QVector3D(1, 2, 3);
        QTest::newRow("scale") << u"scale(2 3 4)"_s << QVector3D(1, 1, 1) << QVector3D(2, 3, 4);
        QTest::newRow("uniform scale") << u"scale(2)"_s << QVector3D(1, 2, 3) << QVector3D(2, 4, 6);
        QTest::newRow("rotatez degrees") << u"rotatez(90)"_s << QVector3D(1, 0, 0) << QVector3D(0, 1, 0);
        QTest::newRow("rotatex with unit") << u"rotatex(90deg)"_s << QVector3D(0, 1, 0) << QVector3D(0, 0, 1);
        QTest::newRow("rotatey radians") << u"rotatey(1.5707963268rad)"_s << QVector3D(0, 0, 1) << QVector3D(1, 0, 0);
        QTest::newRow("in listed order") << u"rotatez(90) translate(10 0 0)"_s << QVector3D(1, 0, 0) << QVector3D(10, 1, 0);
        QTest::newRow("matrix translation") << u"matrix(1 0 0 0 1 0 0 0 1 5 6 7)"_s << QVector3D(0, 0, 0) << QVector3D(5, 6, 7);
        QTest::newRow("matrix columns") << u"matrix(0 1 0 -1 0 0 0 0 1 0 0 0)"_s << QVector3D(1, 0, 0) << QVector3D(0, 1, 0);
        QTest::newRow("matrix with lengths") << u"matrix (1 0 0 0 1 0 0 0 1 -1cm 2mm 0cm)"_s << QVector3D(0, 0, 0) << QVector3D(-1000, 200, 0);
        QTest::newRow("commas") << u"translate(1,2,3)"_s << QVector3D(0, 0, 0) << QVector3D(1, 2, 3);
    }

    void testTransform()
    {
        QFETCH(QString, transform);
        QFETCH(QVector3D, input);
        QFETCH(QVector3D, expected);

        bool ok = false;
        const QMatrix4x4 matrix = odfToMatrix3D(transform, &ok);
        QVERIFY(ok);
        QVERIFY2(fuzzyEqual(matrix.map(input), expected),
                 qPrintable(u"got (%1 %2 %3)"_s.arg(matrix.map(input).x()).arg(matrix.map(input).y()).arg(matrix.map(input).z())));
    }

    void testInvalidTransform()
    {
        bool ok = true;
        odfToMatrix3D(u"skew(1 2)"_s, &ok);
        QVERIFY(!ok);
        odfToMatrix3D(u"translate(1 2)"_s, &ok);
        QVERIFY(!ok);
    }

    void testAngle()
    {
        QCOMPARE(odfToAngle(u"3600"_s, UnitlessAngle::TenthsOfDegree, 0), 2 * M_PI);
        QVERIFY(qFuzzyCompare(odfToAngle(u"180"_s, UnitlessAngle::Degrees, 0), M_PI));
        QVERIFY(qFuzzyCompare(odfToAngle(u"90deg"_s, UnitlessAngle::TenthsOfDegree, 0), M_PI_2));
        QCOMPARE(odfToAngle(u"2rad"_s, UnitlessAngle::TenthsOfDegree, 0), 2.0);
        QCOMPARE(odfToAngle(QString(), UnitlessAngle::TenthsOfDegree, 7), 7.0);
    }

    void testFraction()
    {
        QCOMPARE(odfToFraction(u"50%"_s, 1), 0.5);
        QCOMPARE(odfToFraction(u"0.25"_s, 1), 0.25);
        QCOMPARE(odfToFraction(u"bogus"_s, 1), 1.0);
    }

    void testSceneLength()
    {
        QVERIFY(qAbs(odfToSceneLength(u"1cm"_s, 0) - 1000) < 0.1);
        QVERIFY(qAbs(odfToSceneLength(u"2.5mm"_s, 0) - 250) < 0.1);
        QCOMPARE(odfToSceneLength(u"2500"_s, 0), 2500.0);
        QCOMPARE(odfToSceneLength(QString(), 1000), 1000.0);
    }

    void testCube()
    {
        const Mesh3D mesh = Geometry3D::cube({-1, -2, -3}, {1, 2, 3});
        QCOMPARE(mesh.faces.size(), 6);
        QVERIFY(qAbs(mesh.volume() - 48) < 1e-3);
        verifyOutwardNormals(mesh, {0, 0, 0});
    }

    void testBox()
    {
        const Box3D box = Geometry3D::cube({-1, -2, -3}, {1, 2, 3}).bounds();
        QCOMPARE(box.min, QVector3D(-1, -2, -3));
        QCOMPARE(box.max, QVector3D(1, 2, 3));
        QCOMPARE(box.corners().size(), 8);

        const Box3D rotated = box.transformed(odfToMatrix3D(u"rotatez(90)"_s));
        QVERIFY(fuzzyEqual(rotated.min, {-2, -1, -3}));
        QVERIFY(fuzzyEqual(rotated.max, {2, 1, 3}));
        QVERIFY(Box3D().corners().isEmpty());
    }

    void testMeshTransform()
    {
        Mesh3D mesh = Geometry3D::cube({0, 0, 0}, {1, 1, 1});
        mesh.transform(odfToMatrix3D(u"scale(2) translate(5 5 5)"_s));
        QVERIFY(qAbs(mesh.volume() - 8) < 1e-3);
        verifyOutwardNormals(mesh, {6, 6, 6});
    }

    void testSphere()
    {
        const QVector3D center(10, 20, 30);
        const Mesh3D coarse = Geometry3D::sphere(center, {200, 200, 200}, 12, 12);
        const Mesh3D fine = Geometry3D::sphere(center, {200, 200, 200}, 48, 48);
        const qreal exact = 4.0 / 3.0 * M_PI * 100 * 100 * 100;

        verifyOutwardNormals(fine, center);
        QVERIFY(coarse.volume() < fine.volume());
        QVERIFY(fine.volume() < exact);
        QVERIFY(fine.volume() > exact * 0.98);

        const Mesh3D ellipsoid = Geometry3D::sphere({0, 0, 0}, {200, 100, 50}, 48, 48);
        QVERIFY(qAbs(ellipsoid.volume() / fine.volume() - 1.0 / 8.0) < 1e-3);
    }

    void testExtrude()
    {
        const Mesh3D mesh = Geometry3D::extrude({rectangle(0, 0, 100, 100)}, 50, 1, true, true);
        QCOMPARE(mesh.faces.size(), 6);
        QVERIFY(qAbs(mesh.volume() - 500000) < 1);
        verifyOutwardNormals(mesh, {50, 50, 25});

        // Clockwise input gets the same orientation.
        QPolygonF clockwise = rectangle(0, 0, 100, 100);
        std::reverse(clockwise.begin(), clockwise.end());
        QVERIFY(qAbs(Geometry3D::extrude({clockwise}, 50, 1, true, true).volume() - 500000) < 1);
    }

    void testExtrudeWithHole()
    {
        const Mesh3D mesh = Geometry3D::extrude({rectangle(0, 0, 100, 100), rectangle(25, 25, 75, 75)}, 50, 1, true, true);
        QCOMPARE(mesh.faces.size(), 10);
        QVERIFY(qAbs(mesh.volume() - 375000) < 1);

        const Face3D &front = mesh.faces.at(8);
        QCOMPARE(front.contours.size(), 2);
        QVERIFY(fuzzyEqual(front.normal(), {0, 0, 1}));
    }

    void testExtrudeBackScale()
    {
        const Mesh3D mesh = Geometry3D::extrude({rectangle(0, 0, 100, 100)}, 50, 0.5, true, true);
        const qreal frustum = 50.0 / 3.0 * (10000 + 2500 + 5000);
        QVERIFY(qAbs(mesh.volume() - frustum) < 1);
    }

    void testExtrudeOpenEnds()
    {
        QCOMPARE(Geometry3D::extrude({rectangle(0, 0, 100, 100)}, 50, 1, false, true).faces.size(), 5);
        QCOMPARE(Geometry3D::extrude({rectangle(0, 0, 100, 100)}, 50, 1, false, false).faces.size(), 4);
    }

    void testLathe()
    {
        const int segments = 16;
        const Mesh3D mesh = Geometry3D::lathe({rectangle(10, 0, 20, 30)}, segments, 2 * M_PI, true, true);
        QCOMPARE(mesh.faces.size(), segments * 4);
        const qreal expected = 30 * segments / 2.0 * (400 - 100) * qSin(2 * M_PI / segments);
        QVERIFY(qAbs(mesh.volume() - expected) < 1);

        QPolygonF clockwise = rectangle(10, 0, 20, 30);
        std::reverse(clockwise.begin(), clockwise.end());
        QVERIFY(qAbs(Geometry3D::lathe({clockwise}, segments, 2 * M_PI, true, true).volume() - expected) < 1);
    }

    void testPartialLathe()
    {
        const int segments = 8;
        const Mesh3D mesh = Geometry3D::lathe({rectangle(10, 0, 20, 30)}, segments, M_PI, true, true);
        QCOMPARE(mesh.faces.size(), segments * 4 + 2);
        const qreal expected = 30 * segments / 2.0 * (400 - 100) * qSin(M_PI / segments);
        QVERIFY(qAbs(mesh.volume() - expected) < 1);

        QCOMPARE(Geometry3D::lathe({rectangle(10, 0, 20, 30)}, segments, M_PI, false, false).faces.size(), segments * 4);
    }

    void testLatheOpenProfile()
    {
        // A cone: a line from the axis to the rim; faces touching the axis become triangles.
        const Mesh3D mesh = Geometry3D::lathe({QPolygonF({{0, 100}, {50, 0}})}, 12, 2 * M_PI, true, true);
        QCOMPARE(mesh.faces.size(), 12);
        for (const Face3D &face : mesh.faces) {
            QCOMPARE(face.contours.first().size(), 3);
        }
    }

    void testSvgPath()
    {
        const QList<QPolygonF> square = Geometry3D::polygonsFromSvgPath(u"M 0 0 L 100 0 L 100 100 L 0 100 Z"_s);
        QCOMPARE(square.size(), 1);
        QCOMPARE(square.first().boundingRect(), QRectF(0, 0, 100, 100));

        const QList<QPolygonF> curve = Geometry3D::polygonsFromSvgPath(u"M 0 0 C 0 100 100 100 100 0 Z M 200 0 L 300 0 L 300 100 Z"_s);
        QCOMPARE(curve.size(), 2);
        QVERIFY(curve.first().size() > 5);
    }
};

QTEST_GUILESS_MAIN(TestGeometry3D)
#include "TestGeometry3D.moc"
