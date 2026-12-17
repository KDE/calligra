// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <KoTableColumnStyle.h>
#include <kundo2command.h>

#include <QList>

class QTextTable;

/// Split an unmerged cell into two side by side, keeping the rest of its column as one cell per row.
class SplitTableCellCommand : public KUndo2Command
{
public:
    SplitTableCellCommand(QTextTable *table, int row, int column, KUndo2Command *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    QTextTable *m_table;
    int m_row;
    int m_column;
    bool m_first = true;
    QList<KoTableColumnStyle> m_oldStyles;
    QList<KoTableColumnStyle> m_newStyles;
};
