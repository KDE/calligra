// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "SplitTableCellCommand.h"

#include "KoTableColumnAndRowStyleManager.h"

#include <KLocalizedString>

#include <QTextTable>

SplitTableCellCommand::SplitTableCellCommand(QTextTable *table, int row, int column, KUndo2Command *parent)
    : KUndo2Command(kundo2_i18nc("Table undo action", "Split Cell"), parent)
    , m_table(table)
    , m_row(row)
    , m_column(column)
{
}

namespace
{
void setColumnStyles(KoTableColumnAndRowStyleManager &manager, const QList<KoTableColumnStyle> &styles)
{
    for (int column = 0; column < styles.size(); ++column) {
        manager.setColumnStyle(column, styles[column]);
    }
}
}

void SplitTableCellCommand::undo()
{
    auto manager = KoTableColumnAndRowStyleManager::getManager(m_table);
    manager.removeColumns(m_column + 1, 1);
    setColumnStyles(manager, m_oldStyles);
    KUndo2Command::undo();
}

void SplitTableCellCommand::redo()
{
    auto manager = KoTableColumnAndRowStyleManager::getManager(m_table);
    const int newColumn = m_column + 1;
    if (!m_first) {
        manager.insertColumns(newColumn, 1, m_newStyles[newColumn]);
        setColumnStyles(manager, m_newStyles);
        KUndo2Command::redo();
        return;
    }
    m_first = false;

    // Give unsized columns equal shares first, so only the split column changes width.
    for (int column = 0; column < m_table->columns(); ++column) {
        m_oldStyles.append(manager.columnStyle(column));
        KoTableColumnStyle style = m_oldStyles.last();
        if (!style.hasProperty(KoTableColumnStyle::ColumnWidth) && !style.hasProperty(KoTableColumnStyle::RelativeColumnWidth)) {
            style.setRelativeColumnWidth(1);
        }
        m_newStyles.append(style);
    }
    KoTableColumnStyle &half = m_newStyles[m_column];
    if (half.hasProperty(KoTableColumnStyle::ColumnWidth)) {
        half.setColumnWidth(half.columnWidth() / 2);
    }
    if (half.hasProperty(KoTableColumnStyle::RelativeColumnWidth)) {
        half.setRelativeColumnWidth(half.relativeColumnWidth() / 2);
    }
    const KoTableColumnStyle second = half;
    m_newStyles.insert(newColumn, second);

    m_table->insertColumns(newColumn, 1);
    KoTableColumnAndRowStyleManager::adjustStructure(m_table, Qt::Horizontal, newColumn, 1, m_column);
    manager.insertColumns(newColumn, 1, m_newStyles[newColumn]);
    setColumnStyles(manager, m_newStyles);

    // Qt widens cells spanning the new column; join it to the cells ending just before it.
    for (int row = 0; row < m_table->rows();) {
        const QTextTableCell cell = m_table->cellAt(row, m_column);
        if (row != m_row && cell.column() + cell.columnSpan() == newColumn) {
            m_table->mergeCells(cell.row(), cell.column(), cell.rowSpan(), cell.columnSpan() + 1);
        }
        row = cell.row() + cell.rowSpan();
    }
}
