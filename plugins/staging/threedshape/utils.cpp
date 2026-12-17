/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2012 Inge Wallin <inge@lysator.liu.se>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

// Own
#include "utils.h"

// Qt
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QtMath>

// Calligra
#include <KoUnit.h>

QVector3D odfToVector3D(QString &string)
{
    // The string comes into this function in the form "(0 3.5 0.3)".
    QStringList elements = string.mid(1, string.size() - 2).split(' ', Qt::SkipEmptyParts);
    if (elements.size() != 3)
        return QVector3D(0, 0, 1);
    else
        return QVector3D(elements[0].toDouble(), elements[1].toDouble(), elements[2].toDouble());
}

qreal odfToAngle(const QString &angle, UnitlessAngle unitless, qreal defaultValue)
{
    const QString value = angle.trimmed();
    if (value.isEmpty()) {
        return defaultValue;
    }
    bool ok;
    const qreal number = value.toDouble(&ok);
    if (ok) {
        return qDegreesToRadians(unitless == UnitlessAngle::TenthsOfDegree ? number / 10 : number);
    }
    if (value.endsWith(QLatin1String("rad"))) {
        return value.chopped(3).toDouble();
    }
    return qDegreesToRadians(KoUnit::parseAngle(value, qRadiansToDegrees(defaultValue)));
}

qreal odfToFraction(const QString &percent, qreal defaultValue)
{
    QString value = percent.trimmed();
    const bool isPercent = value.endsWith(u'%');
    if (isPercent) {
        value.chop(1);
    }
    bool ok;
    const qreal number = value.toDouble(&ok);
    if (!ok) {
        return defaultValue;
    }
    return isPercent ? number / 100 : number;
}

qreal odfToSceneLength(const QString &length, qreal defaultValue)
{
    const QString value = length.trimmed();
    if (value.isEmpty()) {
        return defaultValue;
    }
    bool ok;
    const qreal number = value.toDouble(&ok);
    if (ok) {
        return number;
    }
    const qreal points = KoUnit::parseValue(value, qQNaN());
    return qIsNaN(points) ? defaultValue : POINT_TO_MM(points) * 100;
}

QMatrix4x4 odfToMatrix3D(const QString &transform, bool *ok)
{
    static const QRegularExpression item(QStringLiteral("([a-z]+)\\s*\\(([^)]*)\\)"));
    static const QRegularExpression separator(QStringLiteral("[\\s,]+"));

    QMatrix4x4 result;
    bool valid = true;
    auto it = item.globalMatch(transform);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QString name = match.captured(1);
        const QStringList args = match.captured(2).split(separator, Qt::SkipEmptyParts);

        QList<qreal> numbers;
        for (const QString &arg : args) {
            // LibreOffice writes translations as lengths, e.g. "-7.1cm".
            const qreal number = odfToSceneLength(arg, qQNaN());
            valid = valid && (!qIsNaN(number) || name.startsWith(QLatin1String("rotate")));
            numbers.append(qIsNaN(number) ? 0 : number);
        }

        QMatrix4x4 step;
        if (name == QLatin1String("matrix") && numbers.size() == 12) {
            // Column-major: the three axes followed by the translation.
            step = QMatrix4x4(numbers[0],
                              numbers[3],
                              numbers[6],
                              numbers[9],
                              numbers[1],
                              numbers[4],
                              numbers[7],
                              numbers[10],
                              numbers[2],
                              numbers[5],
                              numbers[8],
                              numbers[11],
                              0,
                              0,
                              0,
                              1);
        } else if (name == QLatin1String("translate") && numbers.size() == 3) {
            step.translate(numbers[0], numbers[1], numbers[2]);
        } else if (name == QLatin1String("scale") && numbers.size() == 3) {
            step.scale(numbers[0], numbers[1], numbers[2]);
        } else if (name == QLatin1String("scale") && numbers.size() == 1) {
            step.scale(numbers[0]);
        } else if (name.size() == 7 && name.startsWith(QLatin1String("rotate")) && args.size() == 1) {
            const qreal degrees = qRadiansToDegrees(odfToAngle(args.first(), UnitlessAngle::Degrees, 0));
            const QChar axis = name.at(6);
            step.rotate(degrees, axis == u'x' ? 1 : 0, axis == u'y' ? 1 : 0, axis == u'z' ? 1 : 0);
            valid = valid && (axis == u'x' || axis == u'y' || axis == u'z');
        } else {
            valid = false;
            continue;
        }
        result = step * result;
    }

    if (ok) {
        *ok = valid;
    }
    return result;
}
