/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2009 KO GmbH <cbo@kogmbh.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoTableColumnAndRowStyleManager.h"

#include "styles/KoTableCellStyle.h"
#include "styles/KoTableColumnStyle.h"
#include "styles/KoTableRowStyle.h"
#include "styles/KoTableStyle.h"

#include <QTextBlock>
#include <QTextTable>
#include <QVariant>

#include <algorithm>

class Q_DECL_HIDDEN KoTableColumnAndRowStyleManager::Private : public QSharedData
{
public:
    Private() = default;
    ~Private() = default;
    QVector<KoTableColumnStyle> tableColumnStyles;
    QVector<KoTableRowStyle> tableRowStyles;

    QVector<KoTableCellStyle *> defaultRowCellStyles;
    QVector<KoTableCellStyle *> defaultColumnCellStyles;
};

KoTableColumnAndRowStyleManager::KoTableColumnAndRowStyleManager()
    : d(new Private())
{
}

KoTableColumnAndRowStyleManager::KoTableColumnAndRowStyleManager(const KoTableColumnAndRowStyleManager &rhs)

    = default;

KoTableColumnAndRowStyleManager &KoTableColumnAndRowStyleManager::operator=(const KoTableColumnAndRowStyleManager &rhs) = default;

KoTableColumnAndRowStyleManager::~KoTableColumnAndRowStyleManager() = default;

KoTableColumnAndRowStyleManager KoTableColumnAndRowStyleManager::getManager(QTextTable *table)
{
    QTextTableFormat tableFormat = table->format();

    if (tableFormat.hasProperty(KoTableStyle::ColumnAndRowStyleManager)) {
        return tableFormat.property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
    } else {
        KoTableColumnAndRowStyleManager carsManager;

        QVariant var;
        var.setValue(carsManager);
        tableFormat.setProperty(KoTableStyle::ColumnAndRowStyleManager, var);
        table->setFormat(tableFormat);
        return carsManager;
    }
}

bool KoTableColumnAndRowStyleManager::isProtected(const QTextTable *table)
{
    return table->format().boolProperty(KoTableStyle::TableIsProtected);
}

bool KoTableColumnAndRowStyleManager::isProtected(const QTextTable *table, const QTextTableCell &cell)
{
    const QTextCharFormat format = cell.format();
    if (format.boolProperty(KoTableCellStyle::CellIsProtected)) {
        return true;
    }
    if (!isProtected(table)) {
        return false;
    }
    // In a protected table, cells stay protected unless their style says otherwise (style:cell-protect).
    if (!format.hasProperty(KoTableCellStyle::CellProtection)) {
        return true;
    }
    const auto protection = static_cast<KoTableCellStyle::CellProtectionFlag>(format.intProperty(KoTableCellStyle::CellProtection));
    return protection != KoTableCellStyle::NoProtection && protection != KoTableCellStyle::FormulaHidden;
}

QTextTable *KoTableColumnAndRowStyleManager::subTable(const QTextTableCell &cell)
{
    if (!cell.isValid()) {
        return nullptr;
    }

    QTextTable *subTable = nullptr;
    for (auto it = cell.begin(); it != cell.end(); ++it) {
        if (auto *frame = it.currentFrame()) {
            auto *nested = qobject_cast<QTextTable *>(frame);
            if (subTable || !nested || !nested->format().boolProperty(KoTableStyle::IsSubTable)) {
                return nullptr;
            }
            subTable = nested;
        } else if (const auto block = it.currentBlock(); block.isValid() && !block.text().isEmpty()) {
            return nullptr;
        }
    }
    return subTable;
}

void KoTableColumnAndRowStyleManager::restoreCoveredCells(QTextTable *table, const QRect &splitRange)
{
    auto tableFormat = table->format();
    auto coveredCells = tableFormat.property(KoTableStyle::CoveredCellData).value<CoveredCells>();
    const auto originalCount = coveredCells.size();
    for (int row = splitRange.top(); row <= splitRange.bottom(); ++row) {
        for (int column = splitRange.left(); column <= splitRange.right(); ++column) {
            if (row == splitRange.top() && column == splitRange.left()) {
                continue;
            }

            auto cell = table->cellAt(row, column);
            auto format = cell.format().toTableCellFormat();
            // Qt copies the merged cell's format into the new cells.
            format.clearProperty(KoTableCellStyle::OdfCellValues);
            format.clearProperty(KoTableCellStyle::InlineRdf);

            const auto payload = coveredCells.constFind({row, column});
            if (payload != coveredCells.cend()) {
                format = payload->format;
            }
            if (payload != coveredCells.cend() && payload->content) {
                auto cursor = cell.firstCursorPosition();
                cursor.setBlockFormat(payload->content->firstBlock);
                cursor.setBlockCharFormat(payload->content->firstBlockCharacters);
                cursor.insertFragment(payload->content->fragment);
                coveredCells.remove({row, column});
            }
            // Inserting a fragment can change the cell's boundary character format.
            table->cellAt(row, column).setFormat(format);
        }
    }

    if (coveredCells.size() != originalCount) {
        if (coveredCells.isEmpty()) {
            tableFormat.clearProperty(KoTableStyle::CoveredCellData);
        } else {
            tableFormat.setProperty(KoTableStyle::CoveredCellData, QVariant::fromValue(coveredCells));
        }
        table->setFormat(tableFormat);
    }
}

KoTableColumnAndRowStyleManager::Structure KoTableColumnAndRowStyleManager::structure(const QTextTable *table, Qt::Orientation orientation)
{
    const auto property = orientation == Qt::Vertical ? KoTableStyle::RowStructure : KoTableStyle::ColumnStructure;
    return table->format().property(property).value<Structure>();
}

void KoTableColumnAndRowStyleManager::setStructure(QTextTable *table, Qt::Orientation orientation, const Structure &structure)
{
    const auto property = orientation == Qt::Vertical ? KoTableStyle::RowStructure : KoTableStyle::ColumnStructure;
    QTextTableFormat format = table->format();
    format.setProperty(property, QVariant::fromValue(structure));
    if (orientation == Qt::Vertical) {
        int headingRows = 0;
        for (const auto &range : structure) {
            if (range.kind == StructureRange::Header && range.start == headingRows) {
                headingRows = range.end;
            }
        }
        format.setProperty(KoTableStyle::NumberHeadingRows, headingRows);
    }
    table->setFormat(format);
}

void KoTableColumnAndRowStyleManager::adjustStructure(QTextTable *table, Qt::Orientation orientation, int position, int count, int source)
{
    QTextTableFormat format = table->format();
    bool metadataChanged = false;
    if (format.hasProperty(KoTableStyle::CoveredCellData)) {
        const auto cells = format.property(KoTableStyle::CoveredCellData).value<CoveredCells>();
        CoveredCells shifted;
        for (auto it = cells.cbegin(); it != cells.cend(); ++it) {
            auto coordinate = it.key();
            int &index = orientation == Qt::Vertical ? coordinate.first : coordinate.second;
            if (count < 0 && index >= position && index < position - count) {
                continue;
            }
            if (index >= position) {
                index += count;
            }
            shifted.insert(coordinate, it.value());
        }
        format.setProperty(KoTableStyle::CoveredCellData, QVariant::fromValue(shifted));
        metadataChanged = true;
    }
    if (orientation == Qt::Vertical && format.hasProperty(KoTableStyle::SoftPageBreakRows)) {
        auto breaks = format.property(KoTableStyle::SoftPageBreakRows).value<QList<int>>();
        for (int &row : breaks) {
            if (row >= position) {
                row = count > 0 ? row + count : qMax(position, row + count);
            }
        }
        const int rowCount = table->rows() + qMin(0, count);
        breaks.removeIf([rowCount](int row) {
            return row >= rowCount;
        });
        breaks.erase(std::unique(breaks.begin(), breaks.end()), breaks.end());
        format.setProperty(KoTableStyle::SoftPageBreakRows, QVariant::fromValue(breaks));
        metadataChanged = true;
    }
    if (metadataChanged) {
        table->setFormat(format);
    }

    auto ranges = structure(table, orientation);
    if (ranges.isEmpty()) {
        return;
    }

    for (auto &range : ranges) {
        if (count > 0) {
            const bool inside = range.start <= source && source < range.end;
            if (!inside && range.start >= position) {
                range.start += count;
                range.end += count;
            } else if (inside) {
                range.end += count;
            }
        } else {
            const auto shift = [position, count](int boundary) {
                return boundary - qBound(0, boundary - position, -count);
            };
            range.start = shift(range.start);
            range.end = shift(range.end);
        }
    }
    ranges.removeIf([](const StructureRange &range) {
        return range.start == range.end;
    });
    setStructure(table, orientation, ranges);
}

void KoTableColumnAndRowStyleManager::setColumnStyle(int column, const KoTableColumnStyle &columnStyle)
{
    Q_ASSERT(column >= 0);

    if (column < 0) {
        return;
    }

    if (column < d->tableColumnStyles.size() && d->tableColumnStyles.value(column) == columnStyle) {
        return;
    }

    // TODO: just resize() if needed should work as well
    d->tableColumnStyles.reserve(column + 1);
    while (column >= d->tableColumnStyles.size())
        d->tableColumnStyles.append(KoTableColumnStyle());

    d->tableColumnStyles.replace(column, columnStyle);
}

void KoTableColumnAndRowStyleManager::insertColumns(int column, int numberColumns, const KoTableColumnStyle &columnStyle)
{
    Q_ASSERT(column >= 0);
    Q_ASSERT(numberColumns >= 0);

    if (column < 0 || numberColumns < 0) {
        return;
    }

    // TODO: just resize() if needed should work as well
    d->tableColumnStyles.reserve(column + numberColumns);
    while (column > d->tableColumnStyles.size())
        d->tableColumnStyles.append(KoTableColumnStyle());

    d->tableColumnStyles.insert(column, numberColumns, columnStyle);
}

void KoTableColumnAndRowStyleManager::removeColumns(int column, int numberColumns)
{
    Q_ASSERT(column >= 0);
    Q_ASSERT(numberColumns >= 0);

    if (column >= d->tableColumnStyles.size() || column < 0 || numberColumns < 0) {
        return;
    }

    d->tableColumnStyles.remove(column, numberColumns);
}

KoTableColumnStyle KoTableColumnAndRowStyleManager::columnStyle(int column) const
{
    Q_ASSERT(column >= 0);

    if (column < 0) {
        return KoTableColumnStyle();
    }

    return d->tableColumnStyles.value(column);
}

void KoTableColumnAndRowStyleManager::setRowStyle(int row, const KoTableRowStyle &rowStyle)
{
    Q_ASSERT(row >= 0);

    if (row < 0) {
        return;
    }

    if (row < d->tableRowStyles.size() && d->tableRowStyles.value(row) == rowStyle) {
        return;
    }

    // TODO: just resize() if needed should work as well
    d->tableRowStyles.reserve(row + 1);
    while (row >= d->tableRowStyles.size())
        d->tableRowStyles.append(KoTableRowStyle());

    d->tableRowStyles.replace(row, rowStyle);
}

void KoTableColumnAndRowStyleManager::insertRows(int row, int numberRows, const KoTableRowStyle &rowStyle)
{
    Q_ASSERT(row >= 0);
    Q_ASSERT(numberRows >= 0);

    if (row < 0 || numberRows < 0) {
        return;
    }

    // TODO: just resize() if needed should work as well
    d->tableRowStyles.reserve(row + numberRows);
    while (row > d->tableRowStyles.size())
        d->tableRowStyles.append(KoTableRowStyle());

    d->tableRowStyles.insert(row, numberRows, rowStyle);
}

void KoTableColumnAndRowStyleManager::removeRows(int row, int numberRows)
{
    Q_ASSERT(row >= 0);
    Q_ASSERT(numberRows >= 0);

    if (row >= d->tableRowStyles.size() || row < 0 || numberRows < 0) {
        return;
    }

    d->tableRowStyles.remove(row, numberRows);
}

KoTableRowStyle KoTableColumnAndRowStyleManager::rowStyle(int row) const
{
    Q_ASSERT(row >= 0);

    if (row < 0) {
        return KoTableRowStyle();
    }

    return d->tableRowStyles.value(row);
}

KoTableCellStyle *KoTableColumnAndRowStyleManager::defaultColumnCellStyle(int column) const
{
    Q_ASSERT(column >= 0);

    return d->defaultColumnCellStyles.value(column);
}

void KoTableColumnAndRowStyleManager::setDefaultColumnCellStyle(int column, KoTableCellStyle *cellStyle)
{
    Q_ASSERT(column >= 0);

    if (column < d->defaultColumnCellStyles.size() && d->defaultColumnCellStyles.value(column) == cellStyle) {
        return;
    }

    while (column > d->defaultColumnCellStyles.size())
        d->defaultColumnCellStyles.append(nullptr);

    d->defaultColumnCellStyles.append(cellStyle);
}

KoTableCellStyle *KoTableColumnAndRowStyleManager::defaultRowCellStyle(int row) const
{
    Q_ASSERT(row >= 0);

    return d->defaultRowCellStyles.value(row);
}

void KoTableColumnAndRowStyleManager::setDefaultRowCellStyle(int row, KoTableCellStyle *cellStyle)
{
    Q_ASSERT(row >= 0);

    if (row < d->defaultRowCellStyles.size() && d->defaultRowCellStyles.value(row) == cellStyle) {
        return;
    }

    while (row > d->defaultRowCellStyles.size())
        d->defaultRowCellStyles.append(nullptr);

    d->defaultRowCellStyles.append(cellStyle);
}
