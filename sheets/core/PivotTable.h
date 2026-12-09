// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include "../engine/Value.h"
#include "sheets_core_export.h"

#include <QPoint>
#include <QPointer>
#include <QRect>

namespace Calligra::Sheets
{

class Sheet;

struct CALLIGRA_SHEETS_CORE_EXPORT PivotTable {
    enum class Function {
        Sum,
        Count,
        Average,
        Minimum,
        Maximum,
        CountNumbers,
        Product,
        SampleStandardDeviation,
        PopulationStandardDeviation,
        SampleVariance,
        PopulationVariance,
    };

    QPointer<Sheet> sourceSheet;
    QRect sourceRange;
    QString name;
    int rowField = -1;
    int columnField = -1;
    QList<int> additionalRowFields;
    QList<int> additionalColumnFields;
    int valueField = -1;
    Function function = Function::Sum;
    struct Measure {
        int field;
        Function function;
    };
    QList<Measure> additionalMeasures;
    bool showRowTotals = true;
    bool showColumnTotals = true;
    QPoint outputOrigin{1, 1};
    QSize outputSize;

    QRect outputRange() const
    {
        return QRect(outputOrigin, outputSize);
    }

    static QString functionLabel(Function function);
    bool isValid() const;
    Value summarize() const;
};

}
