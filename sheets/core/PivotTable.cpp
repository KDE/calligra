// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "PivotTable.h"

#include "Cell.h"
#include "Map.h"
#include "Sheet.h"
#include "engine/Region.h"
#include "engine/ValueCalc.h"
#include "engine/calligra_sheets_limits.h"

#include <KLocalizedString>

#include <algorithm>
#include <numeric>
#include <utility>

using namespace Calligra::Sheets;

QString PivotTable::functionLabel(Function function)
{
    switch (function) {
    case Function::Sum:
        return i18nc("Pivot aggregation", "Sum");
    case Function::Count:
        return i18nc("Pivot aggregation", "Count");
    case Function::Average:
        return i18nc("Pivot aggregation", "Average");
    case Function::Minimum:
        return i18nc("Pivot aggregation", "Minimum");
    case Function::Maximum:
        return i18nc("Pivot aggregation", "Maximum");
    case Function::CountNumbers:
        return i18nc("Pivot aggregation", "Count Numbers");
    case Function::Product:
        return i18nc("Pivot aggregation", "Product");
    case Function::SampleStandardDeviation:
        return i18nc("Pivot aggregation", "Standard Deviation (Sample)");
    case Function::PopulationStandardDeviation:
        return i18nc("Pivot aggregation", "Standard Deviation (Population)");
    case Function::SampleVariance:
        return i18nc("Pivot aggregation", "Variance (Sample)");
    case Function::PopulationVariance:
        return i18nc("Pivot aggregation", "Variance (Population)");
    }
    return {};
}

bool PivotTable::isValid() const
{
    const auto validField = [this](int field) {
        return field >= 0 && field < sourceRange.width();
    };
    return sourceSheet && sourceSheet->map()->sheetList().contains(sourceSheet) && Region::isValid(sourceRange) && sourceRange.height() >= 2
        && (rowField == -1 || validField(rowField)) && (columnField == -1 || validField(columnField)) && validField(valueField)
        && std::all_of(additionalRowFields.cbegin(), additionalRowFields.cend(), validField)
        && std::all_of(additionalColumnFields.cbegin(), additionalColumnFields.cend(), validField);
}

namespace
{
struct Aggregate {
    Value sum = Value(0);
    Value product = Value(1);
    Value mean = Value(0);
    Value squaredDeviations = Value(0);
    Value minimum;
    Value maximum;
    Value error;
    int numbers = 0;
    int nonempty = 0;

    void add(const Value &value, ValueCalc *calc)
    {
        if (!value.isEmpty())
            ++nonempty;
        if (value.isError() && !error.isError())
            error = value;
        if (!value.isNumber())
            return;
        sum = calc->add(sum, value);
        if (!numbers || calc->lower(value, minimum))
            minimum = value;
        if (!numbers || calc->greater(value, maximum))
            maximum = value;
        product = calc->mul(product, value);
        ++numbers;
        // Update the mean and variance in one pass without subtracting large sums of squares.
        const Value delta = calc->sub(value, mean);
        mean = calc->add(mean, calc->div(delta, numbers));
        squaredDeviations = calc->add(squaredDeviations, calc->mul(delta, calc->sub(value, mean)));
    }

    Value result(PivotTable::Function function, ValueCalc *calc) const
    {
        if (function == PivotTable::Function::Count)
            return Value(nonempty);
        if (function == PivotTable::Function::CountNumbers)
            return Value(numbers);
        if (error.isError())
            return error;
        switch (function) {
        case PivotTable::Function::Sum:
            return sum;
        case PivotTable::Function::Average:
            return numbers ? calc->div(sum, numbers) : Value::errorDIV0();
        case PivotTable::Function::Minimum:
            return numbers ? minimum : Value(0);
        case PivotTable::Function::Maximum:
            return numbers ? maximum : Value(0);
        case PivotTable::Function::Product:
            return numbers ? product : Value(0);
        case PivotTable::Function::SampleStandardDeviation:
        case PivotTable::Function::PopulationStandardDeviation:
        case PivotTable::Function::SampleVariance:
        case PivotTable::Function::PopulationVariance: {
            const bool sample = function == PivotTable::Function::SampleStandardDeviation || function == PivotTable::Function::SampleVariance;
            const int divisor = numbers - (sample ? 1 : 0);
            if (divisor <= 0)
                return Value::errorDIV0();
            const Value variance = calc->div(squaredDeviations, divisor);
            const bool deviation = function == PivotTable::Function::SampleStandardDeviation || function == PivotTable::Function::PopulationStandardDeviation;
            return deviation ? calc->sqrt(variance) : variance;
        }
        case PivotTable::Function::Count:
        case PivotTable::Function::CountNumbers:
            break;
        }
        return Value::errorVALUE();
    }
};

struct Axis {
    QList<QList<Value>> labels;
    QHash<QList<Value>, int> positions;
    QList<Aggregate> totals;

    int index(const QList<Value> &label)
    {
        QList<Value> key = label;
        for (Value &value : key) {
            if (value.isNumber())
                value = Value(value.asFloat());
        }
        auto found = positions.constFind(key);
        if (found != positions.cend())
            return found.value();
        const int position = labels.size();
        positions.insert(key, position);
        labels.append(label);
        totals.append(Aggregate());
        return position;
    }
    QList<int> displayOrder(bool nested) const
    {
        QList<int> order(labels.size());
        std::iota(order.begin(), order.end(), 0);
        if (nested) {
            std::stable_sort(order.begin(), order.end(), [&](int left, int right) {
                const auto &a = labels.at(left);
                const auto &b = labels.at(right);
                for (qsizetype i = 0; i < a.size(); ++i) {
                    const Value &x = a.at(i);
                    const Value &y = b.at(i);
                    if (x == y)
                        continue;
                    if (x.isNumber() && y.isNumber()) {
                        if (x.asFloat() != y.asFloat())
                            return x.asFloat() < y.asFloat();
                        continue;
                    }
                    if (x.isNumber() != y.isNumber())
                        return x.isNumber();
                    const int comparison = QString::localeAwareCompare(x.asString(), y.asString());
                    if (comparison != 0)
                        return comparison < 0;
                    if (x.type() != y.type())
                        return x.type() < y.type();
                    if (x.asString() != y.asString())
                        return x.asString() < y.asString();
                }
                return false;
            });
        }
        return order;
    }
};
}

Value PivotTable::summarize() const
{
    if (!isValid())
        return Value::errorREF();

    const int rowHeaders = 1 + additionalRowFields.size();
    const int columnHeaders = 1 + additionalColumnFields.size();
    if (!additionalMeasures.isEmpty() && (columnField >= 0 || additionalMeasures.size() > KS_colMax - rowHeaders - 1))
        return Value::errorVALUE();

    ValueCalc *calc = sourceSheet->map()->calc();
    const auto sourceValue = [this](int field, int row) {
        return Cell(sourceSheet, sourceRange.left() + field, row).value();
    };

    if (!additionalMeasures.isEmpty()) {
        PivotTable single = *this;
        single.additionalMeasures.clear();
        const Value first = single.summarize();
        if (first.isError())
            return first;

        Value output(Value::Array);
        output.setElement(rowHeaders, 0, Value(i18nc("Pivot table heading for value fields", "Data")));
        for (unsigned row = 0; row < first.rows(); ++row) {
            for (int column = 0; column <= rowHeaders; ++column)
                output.setElement(column, row + 1, first.element(column, row));
        }
        unsigned column = rowHeaders + 1;
        for (const Measure &measure : additionalMeasures) {
            single.valueField = measure.field;
            single.function = measure.function;
            const Value values = single.summarize();
            if (values.isError() || values.rows() != first.rows())
                return Value::errorVALUE();
            for (unsigned row = 0; row < values.rows(); ++row) {
                for (int label = 0; label < rowHeaders; ++label) {
                    if (values.element(label, row) != first.element(label, row))
                        return Value::errorVALUE();
                }
                output.setElement(column, row + 1, values.element(rowHeaders, row));
            }
            ++column;
        }
        return output;
    }

    const auto labelsFor = [&](int field, const QList<int> &additional, int row) {
        QList<Value> labels;
        if (field >= 0)
            labels.append(sourceValue(field, row));
        for (int extra : additional)
            labels.append(sourceValue(extra, row));
        return labels;
    };
    const auto emptyLabels = [](const QList<Value> &labels) {
        return std::all_of(labels.cbegin(), labels.cend(), [](const Value &value) {
            return value.isEmpty();
        });
    };

    Axis rows;
    Axis columns;
    QHash<std::pair<int, int>, Aggregate> groups;
    Aggregate grandTotal;
    for (int row = sourceRange.top() + 1; row <= sourceRange.bottom(); ++row) {
        const auto rowLabel = labelsFor(rowField, additionalRowFields, row);
        const auto columnLabel = labelsFor(columnField, additionalColumnFields, row);
        const Value data = sourceValue(valueField, row);
        if (emptyLabels(rowLabel) && emptyLabels(columnLabel) && data.isEmpty())
            continue;
        const int r = rows.index(rowLabel);
        const int c = columns.index(columnLabel);
        groups[{r, c}].add(data, calc);
        rows.totals[r].add(data, calc);
        columns.totals[c].add(data, calc);
        grandTotal.add(data, calc);
    }
    if (rows.labels.isEmpty()) {
        rows.index({});
        columns.index({});
    }

    const int width = rowHeaders + columns.labels.size() + (columnField >= 0 && showRowTotals);
    const int height = columnHeaders + rows.labels.size() + (rowField >= 0 && showColumnTotals);
    if (width > KS_colMax || height > KS_rowMax)
        return Value::errorVALUE();

    const Value total(i18nc("Pivot table heading for totals", "Total"));
    const Value blank(i18nc("Pivot table heading for empty source cells", "(empty)"));
    Value output(Value::Array);
    const auto headers = labelsFor(rowField, additionalRowFields, sourceRange.top());
    for (int i = 0; i < headers.size(); ++i)
        output.setElement(i, columnHeaders - 1, headers[i]);
    const auto rowOrder = rows.displayOrder(rowHeaders > 1);
    const auto columnOrder = columns.displayOrder(columnHeaders > 1);
    QList<int> rowPositions(rowOrder.size());
    QList<int> columnPositions(columnOrder.size());
    for (int c = 0; c < columnOrder.size(); ++c) {
        const int group = columnOrder[c];
        columnPositions[group] = c;
        const auto &labels = columns.labels.at(group);
        bool repeated = c > 0;
        for (int level = 0; level < columnHeaders; ++level) {
            const Value label = columnField < 0 ? sourceValue(valueField, sourceRange.top()) : labels.value(level);
            repeated = repeated && labels.value(level) == columns.labels.at(columnOrder[c - 1]).value(level);
            if (!repeated || level == columnHeaders - 1)
                output.setElement(c + rowHeaders, level, label.isEmpty() ? blank : label);
        }
    }
    for (int r = 0; r < rowOrder.size(); ++r) {
        const int group = rowOrder[r];
        rowPositions[group] = r;
        const auto &labels = rows.labels.at(group);
        bool repeated = r > 0;
        for (int level = 0; level < rowHeaders; ++level) {
            const Value label = rowField < 0 ? total : labels.value(level);
            repeated = repeated && labels.value(level) == rows.labels.at(rowOrder[r - 1]).value(level);
            if (!repeated || level == rowHeaders - 1)
                output.setElement(level, r + columnHeaders, label.isEmpty() ? blank : label);
        }
    }
    for (auto it = groups.cbegin(); it != groups.cend(); ++it) {
        const auto [row, column] = it.key();
        output.setElement(columnPositions[column] + rowHeaders, rowPositions[row] + columnHeaders, it.value().result(function, calc));
    }

    if (columnField >= 0 && showRowTotals) {
        output.setElement(width - 1, 0, total);
        for (int r = 0; r < rows.totals.size(); ++r)
            output.setElement(width - 1, rowPositions[r] + columnHeaders, rows.totals.at(r).result(function, calc));
    }
    if (rowField >= 0 && showColumnTotals) {
        output.setElement(0, height - 1, total);
        for (int c = 0; c < columns.totals.size(); ++c)
            output.setElement(columnPositions[c] + rowHeaders, height - 1, columns.totals.at(c).result(function, calc));
    }
    if (rowField >= 0 && columnField >= 0 && showRowTotals && showColumnTotals)
        output.setElement(width - 1, height - 1, grandTotal.result(function, calc));
    if (rowField < 0 && columnField < 0 && groups.isEmpty())
        output.setElement(1, 1, grandTotal.result(function, calc));
    return output;
}
