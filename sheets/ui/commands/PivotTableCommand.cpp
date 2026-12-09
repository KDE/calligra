// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "PivotTableCommand.h"

#include "core/Cell.h"
#include "core/Sheet.h"
#include "core/Style.h"

#include <algorithm>
#include <utility>

using namespace Calligra::Sheets;

PivotTableCommand::PivotTableCommand(Sheet *target, PivotTable definition, Value output)
    : m_previous(std::nullopt)
    , m_definition(std::move(definition))
    , m_output(std::move(output))
    , m_newRange(m_definition.outputOrigin, QSize(m_output.columns(), m_output.rows()))
{
    setSheet(target);
    setText(kundo2_i18nc("Undo action", "Update Pivot Table"));
    m_definition.outputSize = m_newRange.size();
    add(m_newRange, target);
    if (const auto *previous = target->pivotTable(m_definition.outputOrigin))
        m_previous = *previous;
    if (!m_previous)
        return;

    m_oldRange = m_previous->outputRange();
    // Add only the stale cells so overlapping cells are written once.
    if (m_oldRange.width() > m_newRange.width())
        add(QRect(m_newRange.right() + 1, m_newRange.top(), m_oldRange.width() - m_newRange.width(), std::min(m_oldRange.height(), m_newRange.height())),
            target);
    if (m_oldRange.height() > m_newRange.height())
        add(QRect(m_newRange.left(), m_newRange.bottom() + 1, m_oldRange.width(), m_oldRange.height() - m_newRange.height()), target);
}

bool PivotTableCommand::canUpdate() const
{
    if (!m_output.isArray() || !Region::isValid(m_newRange) || (m_definition.sourceSheet == sheet() && m_definition.sourceRange.intersects(m_newRange)))
        return false;
    for (const auto &pivot : sheet()->pivotTables()) {
        if (pivot.outputOrigin != m_definition.outputOrigin && pivot.outputRange().intersects(m_newRange))
            return false;
    }
    const auto importedRanges = sheet()->importedPivotRanges();
    for (const QRect &range : importedRanges) {
        if (range.intersects(m_newRange))
            return false;
    }
    if (sheet()->isProtected())
        return false;
    for (auto it = constBegin(); it != constEnd(); ++it) {
        const QRect range = (*it)->rect();
        for (int row = range.top(); row <= range.bottom(); ++row) {
            for (int column = range.left(); column <= range.right(); ++column) {
                const Cell cell(sheet(), column, row);
                if (cell.isPartOfMerged() || cell.doesMergeCells())
                    return false;
                if (!m_oldRange.contains(column, row) && !cell.isEmpty())
                    return false;
            }
        }
    }
    return isApproved();
}

Value PivotTableCommand::newValue(Element *, int column, int row, bool *, Format::Type *)
{
    return m_newRange.contains(column, row) ? m_output.element(column - m_newRange.left(), row - m_newRange.top()) : Value();
}

bool PivotTableCommand::performCommands()
{
    if (!m_previous)
        return AbstractDataManipulator::performCommands();

    const auto headerColumns = [](const PivotTable &pivot) {
        return 1 + int(pivot.additionalRowFields.size());
    };
    const auto headerRows = [](const PivotTable &pivot) {
        return 1 + int(pivot.additionalColumnFields.size()) + !pivot.additionalMeasures.isEmpty();
    };
    const auto mapOffset = [](int offset, int newSize, int newHeaders, bool newTotal, int oldSize, int oldHeaders, bool oldTotal) {
        oldHeaders = std::min(oldHeaders, oldSize);
        if (offset < newHeaders)
            return std::min(offset, oldHeaders - 1);
        if (newTotal && oldTotal && offset == newSize - 1)
            return oldSize - 1;
        const int lastBody = std::max(oldHeaders - 1, oldSize - 1 - int(oldTotal));
        return std::min(oldHeaders + offset - newHeaders, lastBody);
    };

    // Read the old backgrounds before moving any of them to their new positions.
    QList<std::pair<QPoint, Style>> backgrounds;
    for (auto it = constBegin(); it != constEnd(); ++it) {
        const QRect range = (*it)->rect();
        for (int row = range.top(); row <= range.bottom(); ++row) {
            for (int column = range.left(); column <= range.right(); ++column) {
                const QPoint position(column, row);
                QColor color;
                QBrush brush;
                if (m_newRange.contains(position)) {
                    const int oldColumn = mapOffset(column - m_newRange.left(),
                                                    m_newRange.width(),
                                                    headerColumns(m_definition),
                                                    m_definition.columnField >= 0 && m_definition.showRowTotals,
                                                    m_oldRange.width(),
                                                    headerColumns(*m_previous),
                                                    m_previous->columnField >= 0 && m_previous->showRowTotals);
                    const int oldRow = mapOffset(row - m_newRange.top(),
                                                 m_newRange.height(),
                                                 headerRows(m_definition),
                                                 m_definition.rowField >= 0 && m_definition.showColumnTotals,
                                                 m_oldRange.height(),
                                                 headerRows(*m_previous),
                                                 m_previous->rowField >= 0 && m_previous->showColumnTotals);
                    const Style source = Cell(sheet(), m_oldRange.topLeft() + QPoint(oldColumn, oldRow)).style();
                    color = source.backgroundColor();
                    brush = source.backgroundBrush();
                }
                const Style current = Cell(sheet(), position).style();
                Style background;
                const bool colorChanged = color != current.backgroundColor();
                const bool brushChanged = brush != current.backgroundBrush();
                if (colorChanged)
                    background.setBackgroundColor(color);
                if (brushChanged)
                    background.setBackgroundBrush(brush);
                if (colorChanged || brushChanged)
                    backgrounds.append({position, background});
            }
        }
    }

    if (!AbstractDataManipulator::performCommands())
        return false;
    for (const auto &[position, background] : std::as_const(backgrounds))
        Cell(sheet(), position).setStyle(background);
    return true;
}

bool PivotTableCommand::performNonCommandActions()
{
    sheet()->setPivotTable(m_definition);
    return true;
}

bool PivotTableCommand::undoNonCommandActions()
{
    if (m_previous)
        sheet()->setPivotTable(*m_previous);
    else
        sheet()->removePivotTable(m_definition.outputOrigin);
    return true;
}
