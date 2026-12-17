/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2009 Elvis Stansvik <elvstone@gmail.org>
 * SPDX-FileCopyrightText: 2011 C. Boemann <cbo@kogmbh.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoTextLayoutTableArea.h"

#include "KoCharAreaInfo.h"
#include "KoPointedAt.h"
#include "KoTextLayoutCellHelper.h"
#include "TableIterator.h"

#include <KoStyleManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoTextTableTemplate.h>

#include <QPainter>
#include <QPair>
#include <QRectF>
#include <QTextTable>
#include <QTextTableFormat>

#include "FrameIterator.h"

#include <algorithm>

namespace
{
class VisibleTableTracks
{
public:
    void reset(int count, const KoTableColumnAndRowStyleManager::Structure &groups)
    {
        QList<bool> visible(count, true);
        int hiddenUntil = 0;
        for (const auto &group : groups) {
            if (group.kind == KoTableColumnAndRowStyleManager::StructureRange::HiddenGroup) {
                const int start = qBound(hiddenUntil, group.start, count);
                hiddenUntil = qBound(start, group.end, count);
                std::fill(visible.begin() + start, visible.begin() + hiddenUntil, false);
            }
        }
        m_previous.resize(count + 1);
        m_previous[0] = -1;
        for (int i = 0; i < count; ++i) {
            m_previous[i + 1] = visible[i] ? i : m_previous[i];
        }
        m_next.resize(count + 1);
        m_next[count] = count;
        for (int i = count - 1; i >= 0; --i) {
            m_next[i] = visible[i] ? i : m_next[i + 1];
        }
    }

    bool contains(int index) const
    {
        return index >= 0 && index < m_next.size() - 1 && m_next[index] == index;
    }

    int previous(int boundary) const
    {
        return m_previous[boundary];
    }

    int next(int boundary) const
    {
        return m_next[boundary];
    }

private:
    QList<int> m_previous;
    QList<int> m_next;
};
}

class Q_DECL_HIDDEN KoTextLayoutTableArea::Private
{
public:
    Private()
        : startOfArea(nullptr)
    {
    }
    QVector<QVector<KoTextLayoutArea *>> cellAreas;
    TableIterator *startOfArea;
    TableIterator *endOfArea;
    bool lastRowHasSomething = false;
    VisibleTableTracks rows;
    VisibleTableTracks columns;
    QTextTable *table;
    struct RepeatedRun {
        int start;
        int end;
        qreal offsetX;
        qreal offsetY;
        QVector<qreal> positions; // As laid out originally, start to end inclusive

        qreal position(int row) const
        {
            return positions[row - start];
        }
    };
    // Header rows laid out on an earlier page and repeated at the top of this area.
    QList<RepeatedRun> repeated;
    KoTableColumnAndRowStyleManager carsManager;
    qreal tableWidth;
    QVector<qreal> rowPositions; // we will only fill those that this area covers
    QVector<qreal> columnWidths;
    QVector<qreal> columnPositions;
    bool collapsing;
    KoBorder containingCellBorders;
    KoTextDocumentLayout *documentLayout;

    const RepeatedRun *repeatedRun(int row) const
    {
        for (const auto &run : repeated) {
            if (run.start <= row && row < run.end) {
                return &run;
            }
        }
        return nullptr;
    }

    qreal repeatedBottom() const
    {
        return repeated.isEmpty() ? rowPositions[startOfArea->row] : repeated.last().position(repeated.last().end) + repeated.last().offsetY;
    }

    // The row whose cells border the bottom of the cell, as painted in this area.
    int rowBelow(const QTextTableCell &cell) const
    {
        const int below = cell.row() + cell.rowSpan();
        for (int i = 0; i < repeated.size(); ++i) {
            if (repeated[i].start <= cell.row() && cell.row() < repeated[i].end) {
                if (below < repeated[i].end) {
                    return rows.next(below);
                }
                return i + 1 < repeated.size() ? rows.next(repeated[i + 1].start) : rows.next(startOfArea->row);
            }
        }
        return rows.next(qMax(startOfArea->row, below));
    }

    bool hasVisibleCells() const
    {
        return rows.next(0) < table->rows() && columns.next(0) < table->columns();
    }

    bool showsCell(const QTextTableCell &cell) const
    {
        return rows.next(cell.row()) < cell.row() + cell.rowSpan() && columns.next(cell.column()) < cell.column() + cell.columnSpan();
    }

    int lastVisibleRow(const QTextTableCell &cell) const
    {
        return rows.previous(cell.row() + cell.rowSpan());
    }

    KoTableCellStyle effectiveCellStyle(const QTextTableCell &tableCell);
    KoTableCellStyle templateCellStyle(const QTextTableCell &cell) const;
    KoTableCellStyle cellContentStyle(const QTextTableCell &cell);
    KoTableCellStyle cellStyleWithoutSharedEdges(const QTextTableCell &cell, KoTableCellStyle style) const;
};

KoTableCellStyle KoTextLayoutTableArea::Private::effectiveCellStyle(const QTextTableCell &tableCell)
{
    return cellStyleWithoutSharedEdges(tableCell, templateCellStyle(tableCell));
}

KoTableCellStyle KoTextLayoutTableArea::Private::templateCellStyle(const QTextTableCell &tableCell) const
{
    QTextTableFormat tableFormat = table->format();
    KoTableCellStyle cellStyle(tableCell.format().toTableCellFormat());
    if (documentLayout->styleManager() && table->format().hasProperty(KoTableStyle::TableTemplate)) {
        if (KoTextTableTemplate *tableTemplate = documentLayout->styleManager()->tableTemplate(table->format().intProperty(KoTableStyle::TableTemplate))) {
            // priorities according to ODF 1.2, 16.18 - table:table-template
            if (tableCell.column() == 0 && tableTemplate->firstColumn() && tableFormat.boolProperty(KoTableStyle::UseFirstColumnStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->firstColumn()));
                return cellStyle;
            }

            if (tableCell.column() == (table->columns() - 1) && tableTemplate->lastColumn() && tableFormat.boolProperty(KoTableStyle::UseLastColumnStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->lastColumn()));
                return cellStyle;
            }

            if (tableCell.row() == 0 && tableTemplate->firstRow() && tableFormat.boolProperty(KoTableStyle::UseFirstRowStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->firstRow()));
                return cellStyle;
            }

            if (tableCell.row() == (table->rows() - 1) && tableTemplate->lastRow() && tableFormat.boolProperty(KoTableStyle::UseLastRowStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->lastRow()));
                return cellStyle;
            }

            if (((tableCell.row() + 1) % 2) == 0 && tableTemplate->evenRows() && tableFormat.boolProperty(KoTableStyle::UseBandingRowStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->evenRows()));
                return cellStyle;
            }

            if (((tableCell.row() + 1) % 2) != 0 && tableTemplate->oddRows() && tableFormat.boolProperty(KoTableStyle::UseBandingRowStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->oddRows()));
                return cellStyle;
            }

            if (((tableCell.column() + 1) % 2) == 0 && tableTemplate->evenColumns() && tableFormat.boolProperty(KoTableStyle::UseBandingColumnStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->evenColumns()));
                return cellStyle;
            }

            if (((tableCell.column() + 1) % 2) != 0 && tableTemplate->oddColumns() && tableFormat.boolProperty(KoTableStyle::UseBandingColumnStyles)) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->oddColumns()));
                return cellStyle;
            }

            if (tableTemplate->body()) {
                cellStyle = *(documentLayout->styleManager()->tableCellStyle(tableTemplate->body()));
            }
        }
    }

    return cellStyle;
}

KoTableCellStyle KoTextLayoutTableArea::Private::cellStyleWithoutSharedEdges(const QTextTableCell &cell, KoTableCellStyle style) const
{
    if (!containingCellBorders.hasBorder()) {
        return style;
    }

    auto borders = style.borders();
    const auto shareEdge = [&](KoBorder::BorderSide side, bool perimeter) {
        if (perimeter && containingCellBorders.hasBorder(side)) {
            borders.setBorderData(side, KoBorder::BorderData());
        }
    };
    shareEdge(KoBorder::TopBorder, rows.previous(cell.row()) < 0);
    shareEdge(KoBorder::BottomBorder, rows.next(cell.row() + cell.rowSpan()) == table->rows());
    shareEdge(KoBorder::LeftBorder, columns.previous(cell.column()) < 0);
    shareEdge(KoBorder::RightBorder, columns.next(cell.column() + cell.columnSpan()) == table->columns());
    style.setBorders(borders);
    return style;
}

KoTableCellStyle KoTextLayoutTableArea::Private::cellContentStyle(const QTextTableCell &cell)
{
    auto style = effectiveCellStyle(cell);
    if (KoTableColumnAndRowStyleManager::subTable(cell)) {
        style.setPadding(0);
    }
    return style;
}

KoTextLayoutTableArea::KoTextLayoutTableArea(QTextTable *table, KoTextLayoutArea *parent, KoTextDocumentLayout *documentLayout)
    : KoTextLayoutArea(parent, documentLayout)
    , d(new Private)
{
    Q_ASSERT(table);
    Q_ASSERT(parent);

    d->table = table;
    d->documentLayout = documentLayout;
    d->carsManager = KoTableColumnAndRowStyleManager::getManager(table);

    d->rows.reset(table->rows(), KoTableColumnAndRowStyleManager::structure(table, Qt::Vertical));
    d->columns.reset(table->columns(), KoTableColumnAndRowStyleManager::structure(table, Qt::Horizontal));

    // Resize geometry vectors for the table.
    d->rowPositions.resize(table->rows() + 1);
    d->cellAreas.resize(table->rows());
    for (int row = 0; row < table->rows(); ++row) {
        d->cellAreas[row].resize(table->columns());
    }
    d->collapsing = d->table->format().boolProperty(KoTableStyle::CollapsingBorders);
    if (table->format().boolProperty(KoTableStyle::IsSubTable)) {
        const auto *outer = dynamic_cast<const KoTextLayoutTableArea *>(parent->parent());
        if (outer) {
            const auto cell = outer->d->table->cellAt(table->firstPosition() - 1);
            if (KoTableColumnAndRowStyleManager::subTable(cell) == table) {
                d->containingCellBorders = outer->d->effectiveCellStyle(cell).borders();
            }
        }
    }
}

KoTextLayoutTableArea::~KoTextLayoutTableArea()
{
    // Repeated header rows belong to the area that first laid them out.
    for (int row = 0; row < d->cellAreas.size(); ++row) {
        if (d->repeatedRun(row)) {
            continue;
        }
        for (int col = 0; col < d->cellAreas[row].size(); ++col) {
            delete d->cellAreas[row][col];
        }
    }
    delete d->startOfArea;
    delete d->endOfArea;
    delete d;
}

KoPointedAt KoTextLayoutTableArea::hitTest(const QPointF &point, Qt::HitTestAccuracy accuracy) const
{
    if (!d->hasVisibleCells()) {
        return KoPointedAt();
    }

    int firstRow = d->startOfArea->row;
    int lastRow = d->endOfArea->row;

    if (d->lastRowHasSomething == false) {
        --lastRow;
    }

    if (lastRow < d->startOfArea->row) {
        return KoPointedAt(); // empty
    }

    // Test normal cells.
    if (firstRow <= lastRow && point.y() > d->rowPositions[firstRow] - 3.0 && point.y() < d->rowPositions[lastRow + 1] + 3.0) {
        QVector<qreal>::const_iterator start = d->rowPositions.constBegin() + firstRow;
        QVector<qreal>::const_iterator end = d->rowPositions.constBegin() + lastRow + 1;
        int row = std::lower_bound(start, end, point.y()) - d->rowPositions.constBegin() - 1;
        int column = std::lower_bound(d->columnPositions.constBegin(), d->columnPositions.constEnd(), point.x()) - d->columnPositions.constBegin() - 1;
        row = qBound(firstRow, row, lastRow);
        column = qBound(0, column, d->table->columns() - 1);
        if (!d->rows.contains(row)) {
            const int next = d->rows.next(row);
            row = next <= lastRow ? next : d->rows.previous(row);
            if (row < firstRow) {
                return KoPointedAt();
            }
        }
        if (!d->columns.contains(column)) {
            const int next = d->columns.next(column);
            column = next < d->table->columns() ? next : d->columns.previous(column);
        }
        KoPointedAt pointedAt;
        if ((column == 0 || d->columns.contains(column - 1)) && qAbs(d->columnPositions[column] - point.x()) < 3.0) {
            pointedAt.tableHit = KoPointedAt::ColumnDivider;
        } else if ((column + 1 == d->table->columns() || d->columns.contains(column + 1)) && qAbs(d->columnPositions[column + 1] - point.x()) < 3.0) {
            pointedAt.tableHit = KoPointedAt::ColumnDivider;
            ++column;
        } else if (d->columnPositions[0] < point.x() && point.x() < d->columnPositions[d->table->columns()] && (row == 0 || d->rows.contains(row - 1))
                   && qAbs(d->rowPositions[row] - point.y()) < 3.0) {
            pointedAt.tableHit = KoPointedAt::RowDivider;
        } else if (d->columnPositions[0] < point.x() && point.x() < d->columnPositions[d->table->columns()]
                   && (row + 1 == d->table->rows() || d->rows.contains(row + 1)) && qAbs(d->rowPositions[row + 1] - point.y()) < 3.0) {
            pointedAt.tableHit = KoPointedAt::RowDivider;
            ++row;
        } else {
            QTextTableCell cell = d->table->cellAt(row, column);
            if (const auto *area = d->cellAreas[cell.row()][cell.column()]) {
                pointedAt = area->hitTest(point, accuracy);
            }
        }

        if (pointedAt.tableHit == KoPointedAt::ColumnDivider) {
            if (column > 0) {
                pointedAt.tableLeadSize = d->columnPositions[column] - d->columnPositions[column - 1];
            }
            if (column < d->table->columns()) {
                pointedAt.tableTrailSize = d->columnPositions[column + 1] - d->columnPositions[column];
            }
        } else if (pointedAt.tableHit == KoPointedAt::RowDivider) {
            if (row > 0) {
                pointedAt.tableLeadSize = d->rowPositions[row] - d->rowPositions[row - 1];
            }
            if (row < d->table->rows()) {
                pointedAt.tableTrailSize = d->rowPositions[row + 1] - d->rowPositions[row];
            }
        }
        pointedAt.table = d->table;
        pointedAt.tableRowDivider = row;
        pointedAt.tableColumnDivider = column;
        pointedAt.tableDividerPos = QPointF(d->columnPositions[column], d->rowPositions[row]);
        return pointedAt;
    }

    // Test repeated header row cells.
    for (const auto &run : d->repeated) {
        const QPointF headerPoint = point - QPointF(run.offsetX, run.offsetY);
        if (headerPoint.y() <= run.positions.first() || headerPoint.y() >= run.positions.last()) {
            continue;
        }
        const auto row = qBound(run.start,
                                int(std::lower_bound(run.positions.cbegin(), run.positions.cend(), headerPoint.y()) - run.positions.cbegin()) + run.start - 1,
                                run.end - 1);
        int column = std::lower_bound(d->columnPositions.constBegin(), d->columnPositions.constEnd(), headerPoint.x()) - d->columnPositions.constBegin() - 1;
        column = qBound(0, column, d->table->columns() - 1);
        if (!d->rows.contains(row)) {
            return KoPointedAt();
        }
        if (!d->columns.contains(column)) {
            const int next = d->columns.next(column);
            column = next < d->table->columns() ? next : d->columns.previous(column);
        }
        KoPointedAt pointedAt;
        if ((column == 0 || d->columns.contains(column - 1)) && qAbs(d->columnPositions[column] - headerPoint.x()) < 3.0) {
            pointedAt.tableHit = KoPointedAt::ColumnDivider;
        } else if ((column + 1 == d->table->columns() || d->columns.contains(column + 1)) && qAbs(d->columnPositions[column + 1] - headerPoint.x()) < 3.0) {
            pointedAt.tableHit = KoPointedAt::ColumnDivider;
            ++column;
        } else {
            QTextTableCell cell = d->table->cellAt(row, column);
            if (const auto *area = d->cellAreas[cell.row()][cell.column()]) {
                pointedAt = area->hitTest(headerPoint, accuracy);
            }
        }
        if (pointedAt.tableHit == KoPointedAt::ColumnDivider) {
            if (column > 0) {
                pointedAt.tableLeadSize = d->columnPositions[column] - d->columnPositions[column - 1];
            }
            if (column < d->table->columns()) {
                pointedAt.tableTrailSize = d->columnPositions[column + 1] - d->columnPositions[column];
            }
        }
        pointedAt.table = d->table;
        pointedAt.tableRowDivider = row;
        pointedAt.tableColumnDivider = column;
        pointedAt.tableDividerPos = QPointF(d->columnPositions[column], run.position(row) + run.offsetY);
        return pointedAt;
    }

    return KoPointedAt();
}

QVector<KoCharAreaInfo> KoTextLayoutTableArea::generateCharAreaInfos() const
{
    if (!d->hasVisibleCells()) {
        return {};
    }

    QVector<KoCharAreaInfo> result;

    if (d->startOfArea == nullptr) { // We have not been layouted yet
        return result;
    }

    int lastRow = d->endOfArea->row;
    if (d->lastRowHasSomething == false) {
        --lastRow;
    }
    if (lastRow < d->startOfArea->row) {
        return result; // empty
    }

    for (const auto &run : d->repeated) {
        for (int row = run.start; row < run.end; ++row) {
            for (int column = 0; column < d->table->columns(); ++column) {
                const auto cell = d->table->cellAt(row, column);
                if (cell.row() != row || cell.column() != column || !d->cellAreas[row][column]) {
                    continue;
                }
                auto infos = d->cellAreas[row][column]->generateCharAreaInfos();
                for (auto &info : infos) {
                    info.rect.translate(run.offsetX, run.offsetY);
                }
                result.append(infos);
            }
        }
    }

    QSet<QPair<int, int>> visitedCells;
    const int firstRow = d->startOfArea->row;
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = 0; column < d->table->columns(); ++column) {
            QTextTableCell tableCell = d->table->cellAt(row, column);

            const int testRow = (row == firstRow ? tableCell.row() : row);
            if (d->cellAreas[testRow][column] && !visitedCells.contains(QPair<int, int>(testRow, column))) {
                const int column = tableCell.column();

                result.append(d->cellAreas[testRow][column]->generateCharAreaInfos());
                visitedCells.insert(QPair<int, int>(testRow, column));
            }
        }
    }

    return result;
}

QRectF KoTextLayoutTableArea::selectionBoundingBox(QTextCursor &cursor) const
{
    if (!d->hasVisibleCells()) {
        return QRectF();
    }

    int lastRow = d->endOfArea->row;
    if (d->lastRowHasSomething == false) {
        --lastRow;
    }
    if (lastRow < d->startOfArea->row) {
        return QRectF(); // empty
    }

    const int firstRow = d->startOfArea->row;
    QTextTableCell startTableCell = d->table->cellAt(cursor.selectionStart());
    QTextTableCell endTableCell = d->table->cellAt(cursor.selectionEnd());

    if (startTableCell == endTableCell) {
        KoTextLayoutArea *area = d->cellAreas[startTableCell.row()][startTableCell.column()];
        if (const auto *run = d->repeatedRun(startTableCell.row())) {
            return area ? area->selectionBoundingBox(cursor).translated(run->offsetX, run->offsetY) : QRectF();
        }
        if (startTableCell.row() + startTableCell.rowSpan() <= d->startOfArea->row || startTableCell.row() > lastRow) {
            return QRectF(); // cell is not in this area
        }
        return area ? area->selectionBoundingBox(cursor) : QRectF();
    } else {
        int selectionRow;
        int selectionColumn;
        int selectionRowSpan;
        int selectionColumnSpan;
        cursor.selectedTableCells(&selectionRow, &selectionRowSpan, &selectionColumn, &selectionColumnSpan);

        // Rows before the area start are either repeated here or not shown at all.
        const auto edge = [this, firstRow, lastRow](int row) {
            for (const auto &run : d->repeated) {
                if (row <= run.end) {
                    return run.position(qMax(row, run.start)) + run.offsetY;
                }
            }
            return d->rowPositions[qBound(firstRow, row, lastRow + 1)];
        };
        const qreal top = edge(selectionRow);
        const qreal bottom = edge(selectionRow + selectionRowSpan);

        return QRectF(d->columnPositions[selectionColumn],
                      top,
                      d->columnPositions[selectionColumn + selectionColumnSpan] - d->columnPositions[selectionColumn],
                      bottom - top);
    }
}

bool KoTextLayoutTableArea::layoutTable(TableIterator *cursor)
{
    d->startOfArea = new TableIterator(cursor);

    // If table is done we create an empty area and return true
    if (cursor->row == d->table->rows() || !d->hasVisibleCells()) {
        cursor->row = d->table->rows();
        d->lastRowHasSomething = false;
        setBottom(top());
        d->endOfArea = new TableIterator(cursor);
        return true;
    }
    layoutColumns();

    const bool first = cursor->row == 0;
    const auto isHeaderRow = [cursor](int row) {
        return std::any_of(cursor->headerRuns.cbegin(), cursor->headerRuns.cend(), [row](const auto &run) {
            return run.start <= row && row < run.end;
        });
    };

    const auto startArea = [this, cursor, first](bool repeatHeaders) {
        for (const auto &run : std::as_const(d->repeated)) {
            for (int row = run.start; row < run.end; ++row) {
                d->cellAreas[row].fill(nullptr);
            }
        }
        d->repeated.clear();
        qreal y = top();
        if (first) {
            y += d->table->format().topMargin();
        } else if (repeatHeaders) {
            for (const auto &run : std::as_const(cursor->headerRuns)) {
                if (!run.repeatsBefore(cursor->row)) {
                    continue;
                }
                d->repeated.append({run.start, run.end, d->columnPositions[0] - run.positionX, y - run.rowPositions.first(), run.rowPositions});
                for (int row = run.start; row < run.end; ++row) {
                    d->cellAreas[row] = run.cellAreas[row - run.start];
                }
                y += run.rowPositions.last() - run.rowPositions.first();
            }
        }
        d->rowPositions[cursor->row] = y;
        setBottom(y);
    };

    const auto format = d->table->format();
    const bool mayBreak = !format.hasProperty(KoTableStyle::MayBreakBetweenRows) || format.boolProperty(KoTableStyle::MayBreakBetweenRows);
    const auto softPageBreakRows =
        parent()->acceptsPageBreak() && mayBreak ? format.property(KoTableStyle::SoftPageBreakRows).value<QList<int>>() : QList<int>();
    // Area bottom once the rows before the key are done, for moving headers to the next page.
    QHash<int, qreal> bottoms;

    const auto layoutRows = [&]() {
        auto softBreak = std::upper_bound(softPageBreakRows.cbegin(), softPageBreakRows.cend(), cursor->row);
        bool complete = false;
        qreal topBorderWidth = 0;
        qreal bottomBorderWidth = 0;
        qreal dummyWidth = 0;

        bottoms.insert(cursor->row, bottom());
        collectBorderThicknesss(d->rows.previous(cursor->row), dummyWidth, topBorderWidth);
        collectBorderThicknesss(d->rows.next(cursor->row), topBorderWidth, bottomBorderWidth);
        do {
            qreal nextBottomBorderWidth = 0;
            if (d->rows.contains(cursor->row)) {
                collectBorderThicknesss(d->rows.next(cursor->row + 1), bottomBorderWidth, nextBottomBorderWidth);
            }

            d->lastRowHasSomething = false;

            complete = layoutRow(cursor, topBorderWidth, bottomBorderWidth);

            if (d->rows.contains(cursor->row)) {
                setBottom(d->rowPositions[cursor->row + 1] + bottomBorderWidth);
                topBorderWidth = bottomBorderWidth;
                bottomBorderWidth = nextBottomBorderWidth;
            }

            if (complete) {
                if (!isHeaderRow(cursor->row) && d->rows.contains(cursor->row)) {
                    setVirginPage(false);
                }
                cursor->row++;
                bottoms.insert(cursor->row, bottom());
                if (softBreak != softPageBreakRows.cend() && *softBreak == cursor->row) {
                    while (softBreak != softPageBreakRows.cend() && *softBreak == cursor->row) {
                        ++softBreak;
                    }
                    if (!virginPage() && !isHeaderRow(cursor->row - 1) && d->rows.contains(cursor->row)) {
                        // Cells merged across the break continue on the next page.
                        cursor->row--;
                        layoutMergedCellsNotEnding(cursor, topBorderWidth, bottomBorderWidth, d->rowPositions[cursor->row + 1]);
                        cursor->row++;
                        d->lastRowHasSomething = false;
                        complete = false;
                    }
                }
            }
        } while (complete && cursor->row < d->table->rows());
        return complete;
    };

    startArea(true);
    bool complete = layoutRows();
    if (!complete && !d->repeated.isEmpty() && virginPage() && cursor->row == d->startOfArea->row && !d->lastRowHasSomething) {
        // The repeated headers leave no room for the rows of this page.
        nukeRow(cursor);
        startArea(false);
        complete = layoutRows();
    }

    if (cursor->row == d->table->rows()) {
        d->lastRowHasSomething = false;
    }

    // Keep header rows together with the first row that follows them.
    for (bool moved = !complete; moved;) {
        moved = false;
        for (const auto &run : std::as_const(cursor->headerRuns)) {
            // Stranded when part of the header is here but not the row it belongs to.
            bool stranded = run.start < cursor->row && cursor->row < run.end;
            if (cursor->row == run.start) {
                stranded = d->lastRowHasSomething;
            } else if (cursor->row == run.end) {
                stranded = !d->lastRowHasSomething;
            }
            if (!stranded || run.start < d->startOfArea->row || (run.start == d->startOfArea->row && virginPage())) {
                continue;
            }
            const int restart = run.start;
            for (int row = qMin(cursor->row, d->table->rows() - 1); row >= restart; --row) {
                cursor->row = row;
                nukeRow(cursor);
            }
            setBottom(bottoms.value(restart, d->rowPositions[restart]));
            moved = restart > d->startOfArea->row;
            break;
        }
    }

    // Remember header rows laid out here so that later areas can repeat them.
    const int doneRows = complete ? d->table->rows() : cursor->row;
    for (auto &run : cursor->headerRuns) {
        if (run.start >= d->startOfArea->row && run.end <= doneRows) {
            run.positionX = d->columnPositions[0];
            run.rowPositions = d->rowPositions.mid(run.start, run.end - run.start + 1);
            run.cellAreas = d->cellAreas.mid(run.start, run.end - run.start);
        }
    }

    d->endOfArea = new TableIterator(cursor);

    return complete;
}

void KoTextLayoutTableArea::layoutColumns()
{
    QTextTableFormat tableFormat = d->table->format();

    d->columnPositions.resize(d->table->columns() + 1);
    d->columnWidths.resize(d->table->columns() + 1);

    // Table width.
    d->tableWidth = 0;
    qreal parentWidth = right() - left();
    if (tableFormat.width().rawValue() == 0 || tableFormat.alignment() == Qt::AlignJustify) {
        // We got a zero width value or alignment is justify, so use 100% of parent.
        d->tableWidth = parentWidth - tableFormat.leftMargin() - tableFormat.rightMargin();
    } else {
        if (tableFormat.width().type() == QTextLength::FixedLength) {
            // Fixed length value, so use the raw value directly.
            d->tableWidth = tableFormat.width().rawValue();
        } else if (tableFormat.width().type() == QTextLength::PercentageLength) {
            // Percentage length value, so use a percentage of parent width.
            d->tableWidth = tableFormat.width().rawValue() * (parentWidth / 100) - tableFormat.leftMargin() - tableFormat.rightMargin();
        } else {
            // Unknown length type, so use 100% of parent.
            d->tableWidth = parentWidth - tableFormat.leftMargin() - tableFormat.rightMargin();
        }
    }

    // Column widths.
    qreal availableWidth = d->tableWidth; // Width available for columns.
    QList<int> fixedWidthColumns; // List of fixed width columns.
    QList<int> relativeWidthColumns; // List of relative width columns.
    qreal relativeWidthSum = 0; // Sum of relative column width values.
    int numNonStyleColumns = 0;
    for (int col = 0; col < d->table->columns(); ++col) {
        KoTableColumnStyle columnStyle = d->carsManager.columnStyle(col);

        if (columnStyle.hasProperty(KoTableColumnStyle::RelativeColumnWidth)) {
            // Relative width specified. Will be handled in the next loop.
            d->columnWidths[col] = 0.0;
            relativeWidthColumns.append(col);
            relativeWidthSum += columnStyle.relativeColumnWidth();
        } else if (columnStyle.hasProperty(KoTableColumnStyle::ColumnWidth)) {
            // Only width specified, so use it.
            d->columnWidths[col] = columnStyle.columnWidth();
            fixedWidthColumns.append(col);
            availableWidth -= columnStyle.columnWidth();
        } else {
            // Neither width nor relative width specified.
            d->columnWidths[col] = 0.0;
            relativeWidthColumns.append(col); // handle it as a relative width column without asking for anything
            ++numNonStyleColumns;
        }
    }

    // Handle the case that the fixed size columns are larger then the defined table width
    if (availableWidth < 0.0) {
        if (tableFormat.width().rawValue() == 0 && fixedWidthColumns.count() > 0) {
            // If not table width was defined then we need to scale down the fixed size columns so they match
            // into the width of the table.
            qreal diff = (-availableWidth) / qreal(fixedWidthColumns.count());
            for (int col : std::as_const(fixedWidthColumns)) {
                d->columnWidths[col] = qMax(qreal(0.0), d->columnWidths[col] - diff);
            }
        }
        availableWidth = 0.0;
    }

    // Calculate width to those columns that don't actually request it
    qreal widthForNonWidthColumn = ((1.0 - qMin<qreal>(relativeWidthSum, 1.0)) * availableWidth);
    availableWidth -= widthForNonWidthColumn; // might as well do this calc before dividing by numNonStyleColumns
    if (numNonStyleColumns > 0 && widthForNonWidthColumn > 0.0) {
        widthForNonWidthColumn /= numNonStyleColumns;
    }

    // Relative column widths have now been summed up and can be distributed.
    for (int col : std::as_const(relativeWidthColumns)) {
        KoTableColumnStyle columnStyle = d->carsManager.columnStyle(col);
        if (columnStyle.hasProperty(KoTableColumnStyle::RelativeColumnWidth) || columnStyle.hasProperty(KoTableColumnStyle::ColumnWidth)) {
            d->columnWidths[col] = qMax<qreal>(columnStyle.relativeColumnWidth() * availableWidth / relativeWidthSum, 0.0);
        } else {
            d->columnWidths[col] = widthForNonWidthColumn;
        }
    }

    for (int col = 0; col < d->table->columns(); ++col) {
        if (!d->columns.contains(col)) {
            d->tableWidth -= d->columnWidths[col];
            d->columnWidths[col] = 0;
        }
    }

    d->tableWidth = qMax<qreal>(0, d->tableWidth);

    // Column positions.
    qreal columnPosition = left();
    qreal columnOffset = tableFormat.leftMargin();
    if (tableFormat.alignment() == Qt::AlignRight) {
        // Table is right-aligned, so add all of the remaining space.
        columnOffset += parentWidth - d->tableWidth;
    }
    if (tableFormat.alignment() == Qt::AlignHCenter) {
        // Table is centered, so add half of the remaining space.
        columnOffset += (parentWidth - d->tableWidth) / 2;
    }
    for (int col = 0; col < d->columnPositions.size(); ++col) {
        d->columnPositions[col] = columnPosition + columnOffset;
        // Increment by this column's width.
        columnPosition += d->columnWidths[col];
    }

    // Borders can be outside of the cell (outer-borders) in which case it's need
    // to take them into account to not cut content off.
    qreal leftBorder = 0.0;
    qreal rightBorder = 0.0;
    for (int row = 0; row < d->table->rows(); ++row) {
        if (!d->rows.contains(row)) {
            continue;
        }
        QTextTableCell leftCell = d->table->cellAt(row, d->columns.next(0));
        KoTableCellStyle leftCellStyle = d->effectiveCellStyle(leftCell);
        leftBorder = qMax(leftBorder, leftCellStyle.leftOuterBorderWidth());

        QTextTableCell rightCell = d->table->cellAt(row, d->columns.previous(d->table->columns()));
        KoTableCellStyle rightCellStyle = d->effectiveCellStyle(rightCell);
        rightBorder = qMax(rightBorder, rightCellStyle.rightOuterBorderWidth());
    }

    expandBoundingLeft(d->columnPositions[0] - leftBorder);
    expandBoundingRight(d->columnPositions[d->table->columns()] + rightBorder + leftBorder);
}

void KoTextLayoutTableArea::collectBorderThicknesss(int row, qreal &topBorderWidth, qreal &bottomBorderWidth)
{
    int col = 0;

    if (d->collapsing && d->rows.contains(row)) {
        // let's collect the border info
        while (col < d->table->columns()) {
            QTextTableCell cell = d->table->cellAt(row, col);

            if (d->showsCell(cell) && row == d->lastVisibleRow(cell)) {
                /*
                 * This cell ends vertically in this row, and hence should
                 * contribute to the bottom border.
                 */
                KoTableCellStyle cellStyle = d->effectiveCellStyle(cell);

                topBorderWidth = qMax(cellStyle.topBorderWidth(), topBorderWidth);
                bottomBorderWidth = qMax(cellStyle.bottomBorderWidth(), bottomBorderWidth);
            }
            col += cell.columnSpan(); // Skip across column spans.
        }
    }
}

void KoTextLayoutTableArea::nukeRow(TableIterator *cursor)
{
    for (int column = 0; column < d->table->columns(); ++column) {
        delete d->cellAreas[cursor->row][column];
        d->cellAreas[cursor->row][column] = 0;
        delete cursor->frameIterators[column];
        cursor->frameIterators[column] = 0;
    }
    d->lastRowHasSomething = false;
}

bool KoTextLayoutTableArea::layoutRow(TableIterator *cursor, qreal topBorderWidth, qreal bottomBorderWidth)
{
    int row = cursor->row;

    Q_ASSERT(row >= 0);
    Q_ASSERT(row < d->table->rows());

    if (!d->rows.contains(row)) {
        d->rowPositions[row + 1] = d->rowPositions[row];
        return true;
    }

    /*
     * Implementation Note:
     *
     * An undocumented behavior of QTextTable::cellAt is that requesting a
     * cell that is covered by a spanning cell will return the cell that
     * spans over the requested cell. Example:
     *
     * +------------+------------+
     * |            |            |
     * |            |            |
     * |            +------------+
     * |            |            |
     * |            |            |
     * +------------+------------+
     *
     * table.cellAt(1, 0).row() // Will return 0.
     *
     * In the code below, we rely on this behavior to determine whether
     * a cell "vertically" ends in the current row, as those are the only
     * cells that should contribute to the row height.
     */

    KoTableRowStyle rowStyle = d->carsManager.rowStyle(row);
    qreal rowHeight = rowStyle.rowHeight();
    bool rowHasExactHeight = rowStyle.hasProperty(KoTableRowStyle::RowHeight);
    qreal rowBottom;
    if (rowHasExactHeight) {
        rowBottom = d->rowPositions[row] + rowHeight;
    } else {
        rowBottom = d->rowPositions[row] + rowStyle.minimumRowHeight();
    }

    if (rowBottom > maximumAllowedBottom() && virginPage()) {
        // Nothing precedes the row here, so moving it on would not give it more room.
        rowBottom = maximumAllowedBottom();
        rowHeight = rowBottom - d->rowPositions[row];
    } else if (rowBottom > maximumAllowedBottom()) {
        d->rowPositions[row + 1] = d->rowPositions[row];
        if (cursor->row > d->startOfArea->row) {
            cursor->row--;
            layoutMergedCellsNotEnding(cursor, topBorderWidth, bottomBorderWidth, d->rowPositions[row]);
            cursor->row++;
        }
        return false; // we can't honour minimum or fixed height so don't even try
    }

    bool allCellsFullyDone = true;
    bool anyCellTried = false;
    bool noCellsFitted = true;
    int col = 0;
    while (col < d->table->columns()) {
        // Get the cell format.
        QTextTableCell cell = d->table->cellAt(row, col);

        if (d->showsCell(cell) && row == d->lastVisibleRow(cell)) {
            /*
             * This cell ends vertically in this row, and hence should
             * contribute to the row height.
             */
            bool ignoreMisFittingCell = false;
            KoTableCellStyle cellStyle = d->cellContentStyle(cell);
            anyCellTried = true;

            qreal maxBottom = maximumAllowedBottom();

            qreal requiredRowHeight = cellStyle.topPadding() + cellStyle.bottomPadding();

            if (rowHasExactHeight) {
                maxBottom = qMin(d->rowPositions[row] + rowHeight, maxBottom);
            }
            maxBottom -= cellStyle.bottomPadding();

            qreal areaTop = d->rowPositions[qMax(cell.row(), d->startOfArea->row)] + cellStyle.topPadding();

            if (d->collapsing) {
                areaTop += topBorderWidth;
                maxBottom -= bottomBorderWidth;
                requiredRowHeight += bottomBorderWidth + topBorderWidth;
            } else {
                areaTop += cellStyle.topBorderWidth();
                maxBottom -= cellStyle.bottomBorderWidth();
                requiredRowHeight += cellStyle.bottomBorderWidth() + cellStyle.topBorderWidth();
            }

            if (rowHasExactHeight && (rowHeight < requiredRowHeight)) {
                ignoreMisFittingCell = true;
            }

            if (maxBottom < areaTop && !ignoreMisFittingCell) {
                d->rowPositions[row + 1] = d->rowPositions[row];
                nukeRow(cursor);
                if (cursor->row > d->startOfArea->row) {
                    cursor->row--;
                    layoutMergedCellsNotEnding(cursor, topBorderWidth, bottomBorderWidth, d->rowPositions[row]);
                    cursor->row++;
                }
                return false; // we can't honour the borders so give up doing row
            }

            KoTextLayoutArea *cellArea = new KoTextLayoutArea(this, documentLayout());
            d->cellAreas[cell.row()][cell.column()] = cellArea;

            qreal left = d->columnPositions[col] + cellStyle.leftPadding() + cellStyle.leftInnerBorderWidth();
            qreal right = qMax(left, d->columnPositions[col + cell.columnSpan()] - cellStyle.rightPadding() - cellStyle.rightInnerBorderWidth());

            cellArea->setReferenceRect(left, right, areaTop, maxBottom);

            cellArea->setVirginPage(virginPage());
            cellArea->setLayoutEnvironmentResctictions(true, true);

            FrameIterator *cellCursor = cursor->frameIterator(col);

            bool cellFully = cellArea->layout(cellCursor);
            allCellsFullyDone = allCellsFullyDone && (cellFully || rowHasExactHeight);

            noCellsFitted = noCellsFitted && (cellArea->top() >= cellArea->bottom()) && !ignoreMisFittingCell;

            if (!rowHasExactHeight) {
                /*
                 * Now we know how much height this cell contributes to the row,
                 * and can determine whether the row height will grow.
                 */
                if (d->collapsing) {
                    rowBottom = qMax(cellArea->bottom() + cellStyle.bottomPadding(), rowBottom);
                } else {
                    rowBottom = qMax(cellArea->bottom() + cellStyle.bottomPadding() + cellStyle.bottomBorderWidth(), rowBottom);
                }
                rowBottom =
                    qMax(rowBottom, documentLayout()->maxYOfAnchoredObstructions(cell.firstCursorPosition().position(), cell.lastCursorPosition().position()));
            }

            d->lastRowHasSomething = true; // last row contains something (even if empty)
        }

        col += cell.columnSpan(); // Skip across column spans.
    }

    if (allCellsFullyDone) {
        for (col = 0; col < d->table->columns(); ++col) {
            QTextTableCell cell = d->table->cellAt(row, col);

            if (d->showsCell(cell) && row == d->lastVisibleRow(cell)) {
                delete cursor->frameIterators[col];
                cursor->frameIterators[col] = 0;
            }
        }
    }

    // A row that must not split moves to the next page unless it already starts one.
    const bool keepRowTogether = rowStyle.keepTogether() && !virginPage();
    if ((anyCellTried && noCellsFitted && !rowHasExactHeight && !allCellsFullyDone) || (keepRowTogether && !allCellsFullyDone)) {
        d->rowPositions[row + 1] = d->rowPositions[row];
        nukeRow(cursor);
        if (cursor->row > d->startOfArea->row) {
            cursor->row--;
            layoutMergedCellsNotEnding(cursor, topBorderWidth, bottomBorderWidth, d->rowPositions[row]);
            cursor->row++;
        }
        return false; // we can't honour the anything inside so give up doing row
    }

    if (!allCellsFullyDone) {
        layoutMergedCellsNotEnding(cursor, topBorderWidth, bottomBorderWidth, rowBottom);
    } else {
        // Cells all ended naturally, so we can now do vertical alignment
        // Stop! Other odf implementors also only do it if all cells are fully done
        col = 0;
        while (col < d->table->columns()) {
            QTextTableCell cell = d->table->cellAt(row, col);

            if (d->showsCell(cell) && row == d->lastVisibleRow(cell)) {
                // cell ended in this row
                KoTextLayoutArea *cellArea = d->cellAreas[cell.row()][cell.column()];
                KoTableCellStyle cellStyle = d->effectiveCellStyle(cell);

                if (cellStyle.alignment() & Qt::AlignBottom) {
                    if (true /*FIXME test no page based shapes interfering*/) {
                        cellArea->setVerticalAlignOffset(rowBottom - cellArea->bottom());
                    }
                }
                if (cellStyle.alignment() & Qt::AlignVCenter) {
                    if (true /*FIXME test no page based shapes interfering*/) {
                        cellArea->setVerticalAlignOffset((rowBottom - cellArea->bottom()) / 2);
                    }
                }
            }
            col += cell.columnSpan(); // Skip across column spans.
        }
    }

    // Adjust Y position of NEXT row.
    // This is nice since the outside layout routine relies on the next row having a correct y position
    // the first row y position is set in layout()
    d->rowPositions[row + 1] = rowBottom;

    return allCellsFullyDone;
}

bool KoTextLayoutTableArea::layoutMergedCellsNotEnding(TableIterator *cursor, qreal topBorderWidth, qreal bottomBorderWidth, qreal rowBottom)
{
    Q_UNUSED(topBorderWidth)
    Q_UNUSED(bottomBorderWidth)

    // Let's make sure all merged cells in this row, that don't end in this row get's a layout
    int row = cursor->row;
    int col = 0;
    while (col < d->table->columns()) {
        QTextTableCell cell = d->table->cellAt(row, col);
        if (d->showsCell(cell) && row < d->lastVisibleRow(cell)) {
            // TODO do all of the following like in layoutRow()
            KoTableCellStyle cellStyle = d->cellContentStyle(cell);

            KoTextLayoutArea *cellArea = new KoTextLayoutArea(this, documentLayout());

            // Replace any partial area from an earlier row in this same table area.
            delete d->cellAreas[cell.row()][cell.column()];
            d->cellAreas[cell.row()][cell.column()] = cellArea;

            qreal left = d->columnPositions[col] + cellStyle.leftPadding() + cellStyle.leftInnerBorderWidth();
            qreal right = qMax(left, d->columnPositions[col + cell.columnSpan()] - cellStyle.rightPadding() - cellStyle.rightInnerBorderWidth());

            cellArea->setReferenceRect(left,
                                       right,
                                       d->rowPositions[qMax(cell.row(), d->startOfArea->row)] + cellStyle.topPadding() + cellStyle.topBorderWidth(),
                                       rowBottom - cellStyle.bottomPadding() - cellStyle.bottomBorderWidth());

            cellArea->setVirginPage(virginPage());
            cellArea->setLayoutEnvironmentResctictions(true, true);

            FrameIterator *cellCursor = cursor->frameIterator(col);

            cellArea->layout(cellCursor);
        }
        col += cell.columnSpan(); // Skip across column spans.
    }
    return true;
}

void KoTextLayoutTableArea::paint(QPainter *painter, const KoTextDocumentLayout::PaintContext &context)
{
    if (!d->hasVisibleCells()) {
        return;
    }

    if (d->startOfArea == nullptr) // We have not been layouted yet
        return;

    int lastRow = d->endOfArea->row;
    if (d->lastRowHasSomething == false) {
        --lastRow;
    }
    if (lastRow < d->startOfArea->row) {
        return; // empty
    }

    const int firstRow = d->startOfArea->row;

    // Draw table background
    const qreal topY =
        d->repeated.isEmpty() ? d->rowPositions[firstRow] : d->repeated.first().position(d->repeated.first().start) + d->repeated.first().offsetY;
    QRectF tableRect(d->columnPositions[0], topY, d->tableWidth, d->rowPositions[lastRow + 1] - topY);

    painter->fillRect(tableRect, d->table->format().background());

    KoTextDocumentLayout::PaintContext cellContext = context;
    QColor tableBackground = context.background;
    if (d->table->format().hasProperty(QTextFormat::BackgroundBrush)) {
        tableBackground = d->table->format().background().color();
    }

    // Draw header row backgrounds
    for (const auto &run : std::as_const(d->repeated)) {
        for (int row = run.start; row < run.end; ++row) {
            QRectF rowRect(d->columnPositions[0], run.position(row) + run.offsetY, d->tableWidth, run.position(row + 1) - run.position(row));
            painter->fillRect(rowRect, d->carsManager.rowStyle(row).background());
        }
    }

    // Draw plain row backgrounds
    for (int row = firstRow; row <= lastRow; ++row) {
        QRectF rowRect(d->columnPositions[0], d->rowPositions[row], d->tableWidth, d->rowPositions[row + 1] - d->rowPositions[row]);

        KoTableRowStyle rowStyle = d->carsManager.rowStyle(row);

        painter->fillRect(rowRect, rowStyle.background());
    }

    const auto cellBackground = [&](const QTextTableCell &tableCell) {
        cellContext.background = tableBackground;
        QBrush bgBrush = d->effectiveCellStyle(tableCell).background();
        if (bgBrush != Qt::NoBrush) {
            cellContext.background = bgBrush.color();
        }
    };

    QSet<QPair<int, int>> visitedCells;
    // Draw cell backgrounds and contents.
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = 0; column < d->table->columns(); ++column) {
            QTextTableCell tableCell = d->table->cellAt(row, column);

            int testRow = (row == firstRow ? tableCell.row() : row);
            if (d->cellAreas[testRow][column] && !visitedCells.contains(QPair<int, int>(testRow, column))) {
                cellBackground(tableCell);
                paintCell(painter, cellContext, tableCell, d->cellAreas[testRow][column]);
                visitedCells.insert(QPair<int, int>(testRow, column));
            }
        }
    }

    QVector<QLineF> accuBlankBorders;

    bool hasAntialiasing = painter->testRenderHint(QPainter::Antialiasing);

    // Draw repeated header cells, borders second so neighbor cells don't overwrite them.
    bool topRow = true;
    for (const auto &run : std::as_const(d->repeated)) {
        painter->translate(0, run.offsetY);
        for (int row = run.start; row < run.end; ++row) {
            for (int column = 0; column < d->table->columns(); ++column) {
                QTextTableCell tableCell = d->table->cellAt(row, column);
                if (tableCell.row() == row && tableCell.column() == column && d->cellAreas[row][column]) {
                    cellBackground(tableCell);
                    paintCell(painter, cellContext, tableCell, d->cellAreas[row][column]);
                }
            }
        }
        QVector<QLineF> runBlankBorders;
        painter->setRenderHint(QPainter::Antialiasing, true);
        for (int row = run.start; row < run.end; ++row) {
            for (int column = 0; column < d->table->columns(); ++column) {
                QTextTableCell tableCell = d->table->cellAt(row, column);
                if (tableCell.row() == row && tableCell.column() == column && d->cellAreas[row][column]) {
                    paintCellBorders(painter, context, tableCell, topRow && row == run.start, lastRow, &runBlankBorders);
                }
            }
        }
        painter->setRenderHint(QPainter::Antialiasing, hasAntialiasing);
        painter->translate(0, -run.offsetY);
        for (auto &line : runBlankBorders) {
            line.translate(0, run.offsetY);
        }
        accuBlankBorders.append(runBlankBorders);
        topRow = false;
    }

    // Draw cell borders.
    topRow = d->repeated.isEmpty() && firstRow != 0; // are we top row in this area

    painter->setRenderHint(QPainter::Antialiasing, true);
    visitedCells.clear();
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = 0; column < d->table->columns(); ++column) {
            QTextTableCell tableCell = d->table->cellAt(row, column);

            int testRow = row == firstRow ? tableCell.row() : row;
            if (d->cellAreas[testRow][column] && !visitedCells.contains(QPair<int, int>(testRow, column))) {
                paintCellBorders(painter, context, tableCell, topRow, lastRow, &accuBlankBorders);
                visitedCells.insert(QPair<int, int>(testRow, column));
            }
        }
        topRow = false;
    }

    painter->setRenderHint(QPainter::Antialiasing, hasAntialiasing);

    if (context.showTableBorders) {
        QPen pen(painter->pen());
        painter->setPen(QPen(QColor(0, 0, 0, 96), 0));
        painter->drawLines(accuBlankBorders);
        painter->setPen(pen);
    }
}

void KoTextLayoutTableArea::paintCell(QPainter *painter,
                                      const KoTextDocumentLayout::PaintContext &context,
                                      const QTextTableCell &tableCell,
                                      KoTextLayoutArea *frameArea)
{
    int row = tableCell.row();
    int column = tableCell.column();

    // This is an actual cell we want to draw, and not a covered one.
    QRectF bRect(cellBoundingRect(tableCell));

    painter->save();
    painter->setClipRect(bRect, Qt::IntersectClip);

    // Possibly paint the background of the cell
    QBrush background(d->effectiveCellStyle(tableCell).background());
    if (background != Qt::NoBrush) {
        painter->fillRect(bRect, background);
    }

    // Possibly paint the selection of the entire cell
    if (context.showSelections) {
        for (const QAbstractTextDocumentLayout::Selection &selection : std::as_const(context.textContext.selections)) {
            QTextTableCell startTableCell = d->table->cellAt(selection.cursor.selectionStart());
            QTextTableCell endTableCell = d->table->cellAt(selection.cursor.selectionEnd());

            if (startTableCell.isValid() && startTableCell != endTableCell) {
                int selectionRow;
                int selectionColumn;
                int selectionRowSpan;
                int selectionColumnSpan;
                selection.cursor.selectedTableCells(&selectionRow, &selectionRowSpan, &selectionColumn, &selectionColumnSpan);
                if (row >= selectionRow && column >= selectionColumn && row < selectionRow + selectionRowSpan
                    && column < selectionColumn + selectionColumnSpan) {
                    painter->fillRect(bRect, selection.format.background());
                }
            } else if (selection.cursor.selectionStart() < d->table->firstPosition() && selection.cursor.selectionEnd() > d->table->lastPosition()) {
                painter->fillRect(bRect, selection.format.background());
            }
        }
    }

    if (const auto *run = d->repeatedRun(row)) {
        painter->translate(run->offsetX, 0);
    }

    // Paint the content of the cellArea
    frameArea->paint(painter, context);

    painter->restore();
}

void KoTextLayoutTableArea::paintCellBorders(QPainter *painter,
                                             const KoTextDocumentLayout::PaintContext &context,
                                             const QTextTableCell &tableCell,
                                             bool topRow,
                                             int lastRow,
                                             QVector<QLineF> *accuBlankBorders)
{
    Q_UNUSED(context);

    int row = tableCell.row();
    int column = tableCell.column();

    // This is an actual cell we want to draw, and not a covered one.
    KoTableCellStyle cellStyle = d->effectiveCellStyle(tableCell);
    KoTextLayoutCellHelper cellStyleHelper(cellStyle);

    QRectF bRect = cellBoundingRect(tableCell);

    if (d->collapsing) {
        // First the horizontal borders
        const int firstVisibleRow = d->rows.next(row);
        const int precedingRow = d->rows.previous(firstVisibleRow);
        if (precedingRow < 0) {
            cellStyleHelper.drawTopHorizontalBorder(*painter, bRect.x(), bRect.y(), bRect.width(), accuBlankBorders);
        }
        if (topRow && precedingRow >= 0) {
            // in collapsing mode we need to also paint the top border of the area
            int c = d->columns.next(column);
            while (c < column + tableCell.columnSpan()) {
                QTextTableCell tableCellAbove = d->table->cellAt(precedingRow, c);
                QRectF aboveBRect = cellBoundingRect(tableCellAbove);
                qreal x = qMax(bRect.x(), aboveBRect.x());
                qreal x2 = qMin(bRect.right(), aboveBRect.right());
                KoTableCellStyle cellAboveStyle = d->effectiveCellStyle(tableCellAbove);
                KoTextLayoutCellHelper cellAboveStyleHelper(cellAboveStyle);
                cellAboveStyleHelper.drawSharedHorizontalBorder(*painter, cellStyle, x, bRect.y(), x2 - x, accuBlankBorders);
                c = d->columns.next(tableCellAbove.column() + tableCellAbove.columnSpan());
            }
        }
        const int nextRow = d->rowBelow(tableCell);
        if (nextRow == d->table->rows()) {
            // we hit the bottom of the table so just draw the bottom border
            cellStyleHelper.drawBottomHorizontalBorder(*painter, bRect.x(), bRect.bottom(), bRect.width(), accuBlankBorders);
        } else {
            int c = d->columns.next(column);
            while (c < column + tableCell.columnSpan()) {
                QTextTableCell tableCellBelow = d->table->cellAt(nextRow, c);
                QRectF belowBRect = cellBoundingRect(tableCellBelow);
                qreal x = qMax(bRect.x(), belowBRect.x());
                qreal x2 = qMin(bRect.right(), belowBRect.right());
                KoTableCellStyle cellBelowStyle = d->effectiveCellStyle(tableCellBelow);
                cellStyleHelper.drawSharedHorizontalBorder(*painter, cellBelowStyle, x, bRect.bottom(), x2 - x, accuBlankBorders);
                c = d->columns.next(tableCellBelow.column() + tableCellBelow.columnSpan());
            }
        }

        // And then the same treatment for vertical borders
        if (d->columns.previous(column) < 0) {
            cellStyleHelper.drawLeftmostVerticalBorder(*painter, bRect.x(), bRect.y(), bRect.height() + cellStyle.bottomOuterBorderWidth(), accuBlankBorders);
        }
        const int nextColumn = d->columns.next(column + tableCell.columnSpan());
        if (nextColumn == d->table->columns()) {
            // we hit the rightmost edge of the table so draw the rightmost border
            cellStyleHelper.drawRightmostVerticalBorder(*painter,
                                                        bRect.right(),
                                                        bRect.y(),
                                                        bRect.height() + cellStyle.bottomOuterBorderWidth(),
                                                        accuBlankBorders);
        } else {
            // we have cells to the right so draw sharedborders
            int r = d->rows.next(row);
            while (r < row + tableCell.rowSpan() && r <= lastRow) {
                QTextTableCell tableCellRight = d->table->cellAt(r, nextColumn);
                KoTableCellStyle cellRightStyle = d->effectiveCellStyle(tableCellRight);
                QRectF rightBRect = cellBoundingRect(tableCellRight);
                qreal y = qMax(bRect.y(), rightBRect.y());
                qreal y2 = qMin(bRect.bottom() + cellStyle.bottomOuterBorderWidth(), rightBRect.bottom() + cellRightStyle.bottomOuterBorderWidth());
                cellStyleHelper.drawSharedVerticalBorder(*painter, cellRightStyle, bRect.right(), y, y2 - y, accuBlankBorders);
                r = d->rows.next(tableCellRight.row() + tableCellRight.rowSpan());
            }
        }

        // Paint diagonal borders for current cell
        cellStyleHelper.paintDiagonalBorders(*painter, bRect);
    } else { // separating border model
        cellStyleHelper.paintBorders(*painter, bRect, accuBlankBorders);
    }
}

QRectF KoTextLayoutTableArea::cellBoundingRect(const QTextTableCell &cell) const
{
    int row = cell.row();
    int rowSpan = cell.rowSpan();
    const int column = cell.column();
    const int columnSpan = cell.columnSpan();
    const qreal width = d->columnPositions[column + columnSpan] - d->columnPositions[column];

    if (const auto *run = d->repeatedRun(row)) {
        return QRectF(d->columnPositions[column], run->position(row), width, run->position(row + rowSpan) - run->position(row));
    } else {
        int lastRow = d->endOfArea->row;
        if (d->lastRowHasSomething == false) {
            --lastRow;
        }
        if (lastRow < d->startOfArea->row) {
            return QRectF(); // empty
        }

        // Limit cell to within the area
        if (row < d->startOfArea->row) {
            rowSpan -= d->startOfArea->row - row;
            row += d->startOfArea->row - row;
        }
        if (row + rowSpan - 1 > lastRow) {
            rowSpan = lastRow - row + 1;
        }
        const qreal height = d->rowPositions[row + rowSpan] - d->rowPositions[row];
        return QRectF(d->columnPositions[column], d->rowPositions[row], width, height);
    }
}
