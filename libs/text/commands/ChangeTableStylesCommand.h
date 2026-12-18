// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <kundo2command.h>

#include <QList>

class QTextDocument;
class QTextTable;

/// Replace the styles of consecutive columns or rows of a table.
class ChangeTableStylesCommand : public KUndo2Command
{
public:
    ChangeTableStylesCommand(const KUndo2MagicString &text, QTextTable *table, int first, const QList<KoTableColumnStyle> &columns);
    ChangeTableStylesCommand(const KUndo2MagicString &text, QTextTable *table, int first, const QList<KoTableRowStyle> &rows);

    void undo() override;
    void redo() override;

private:
    void apply(const QList<KoTableColumnStyle> &columns, const QList<KoTableRowStyle> &rows);

    QTextDocument *m_document;
    int m_tablePosition;
    int m_first;
    QList<KoTableColumnStyle> m_oldColumns, m_newColumns;
    QList<KoTableRowStyle> m_oldRows, m_newRows;
};
