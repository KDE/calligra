/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2011 C. Boemann KO GmbH <cbo@kogmbh.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#include "TableIterator.h"

#include "KoTextLayoutArea.h"

#include "FrameIterator.h"

#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableStyle.h>

#include <QTextTable>

namespace
{
bool containsWholeCells(const QTextTable *table, int start, int end)
{
    for (int row = start; row < end; ++row) {
        for (int column = 0; column < table->columns(); ++column) {
            const auto cell = table->cellAt(row, column);
            if (cell.row() < start || cell.row() + cell.rowSpan() > end) {
                return false;
            }
        }
    }
    return true;
}
}

TableIterator::HeaderCells::HeaderCells(const QVector<QVector<KoTextLayoutArea *>> &cells)
    : cells(cells)
{
}

TableIterator::HeaderCells::~HeaderCells()
{
    for (const auto &row : cells) {
        qDeleteAll(row);
    }
}

TableIterator::TableIterator(QTextTable *t)
{
    table = t;
    frameIterators.resize(table->columns());
    for (int col = 0; col < table->columns(); ++col) {
        frameIterators[col] = 0;
    }
    row = 0;

    using Range = KoTableColumnAndRowStyleManager::StructureRange;
    const int rows = table->rows();
    const auto structure = KoTableColumnAndRowStyleManager::structure(table, Qt::Vertical);
    const auto addRun = [&](int start, int end) {
        if (start < 0 || end > rows || start >= end || !containsWholeCells(table, start, end)) {
            return;
        }
        int scopeEnd = rows;
        for (const auto &group : structure) {
            if (group.kind != Range::Header && group.start <= start && end <= group.end) {
                scopeEnd = qMin(scopeEnd, group.end);
            }
        }
        headerRuns.append({start, end, scopeEnd});
    };
    for (const auto &range : structure) {
        if (range.kind == Range::Header) {
            addRun(range.start, range.end);
        }
    }
    if (headerRuns.isEmpty()) {
        addRun(0, table->format().property(KoTableStyle::NumberHeadingRows).toInt());
    }
}

TableIterator::TableIterator(TableIterator *other)
{
    table = other->table;
    frameIterators.resize(table->columns());
    for (int col = 0; col < table->columns(); ++col) {
        if (other->frameIterators[col]) {
            frameIterators[col] = new FrameIterator(other->frameIterators[col]);
        } else {
            frameIterators[col] = 0;
        }
    }
    row = other->row;
    headerRuns = other->headerRuns;
}

TableIterator::~TableIterator()
{
    for (int col = 0; col < frameIterators.size(); ++col) {
        delete frameIterators[col];
    }
}

bool TableIterator::operator==(const TableIterator &other) const
{
    if (table != other.table)
        return false;

    if (row != other.row)
        return false;

    if (headerRuns.size() != other.headerRuns.size())
        return false;

    for (int i = 0; i < headerRuns.size(); ++i) {
        if (headerRuns[i].cells != other.headerRuns[i].cells)
            return false;
    }

    for (int col = 0; col < table->columns(); ++col) {
        if (frameIterators[col] && other.frameIterators[col]) {
            if (!(*frameIterators[col] == *(other.frameIterators[col])))
                return false;
        }
    }

    return true;
}

FrameIterator *TableIterator::frameIterator(int column)
{
    FrameIterator *it = nullptr;
    if (row == table->rows()) {
        delete frameIterators[column];
        frameIterators[column] = it;
    } else if (frameIterators[column] == 0) {
        it = new FrameIterator(table->cellAt(row, column));
        it->masterPageName = masterPageName;
        frameIterators[column] = it;
    } else {
        it = frameIterators[column];
    }
    return it;
}
