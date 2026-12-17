/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2012 Inge Wallin <inge@lysator.liu.se>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef THREED_UTILS_H
#define THREED_UTILS_H

// Qt
#include <QMatrix4x4>
#include <QVector3D>

QVector3D odfToVector3D(QString &string);

/// Parses a dr3d:transform list. Like LibreOffice, the transformations are applied in the order they are listed.
QMatrix4x4 odfToMatrix3D(const QString &transform, bool *ok = nullptr);

/// Parses an angle in radians; unitless values are radians, or tenths of a degree when @p tenthsOfDegree is set.
qreal odfToAngle(const QString &angle, bool tenthsOfDegree, qreal defaultValue);

/// Parses a length into 1/100 mm, the unit of 3D scene coordinates. Unitless values are taken as is.
qreal odfToSceneLength(const QString &length, qreal defaultValue);

#endif
