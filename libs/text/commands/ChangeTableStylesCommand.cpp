// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "ChangeTableStylesCommand.h"

#include "KoTableColumnAndRowStyleManager.h"

#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

ChangeTableStylesCommand::ChangeTableStylesCommand(const KUndo2MagicString &text, QTextTable *table, int first, const QList<KoTableColumnStyle> &columns)
    : KUndo2Command(text)
    , m_document(table->document())
    , m_tablePosition(table->firstPosition())
    , m_first(first)
    , m_newColumns(columns)
{
    const auto manager = KoTableColumnAndRowStyleManager::getManager(table);
    for (int i = 0; i < columns.size(); ++i) {
        m_oldColumns.append(manager.columnStyle(first + i));
    }
}

ChangeTableStylesCommand::ChangeTableStylesCommand(const KUndo2MagicString &text, QTextTable *table, int first, const QList<KoTableRowStyle> &rows)
    : KUndo2Command(text)
    , m_document(table->document())
    , m_tablePosition(table->firstPosition())
    , m_first(first)
    , m_newRows(rows)
{
    const auto manager = KoTableColumnAndRowStyleManager::getManager(table);
    for (int i = 0; i < rows.size(); ++i) {
        m_oldRows.append(manager.rowStyle(first + i));
    }
}

void ChangeTableStylesCommand::undo()
{
    apply(m_oldColumns, m_oldRows);
}

void ChangeTableStylesCommand::redo()
{
    apply(m_newColumns, m_newRows);
}

void ChangeTableStylesCommand::apply(const QList<KoTableColumnStyle> &columns, const QList<KoTableRowStyle> &rows)
{
    // Tables are recreated by undo, so find this one again.
    QTextCursor cursor(m_document);
    cursor.setPosition(m_tablePosition);
    QTextTable *table = cursor.currentTable();
    if (!table) {
        return;
    }
    auto manager = KoTableColumnAndRowStyleManager::getManager(table);
    for (int i = 0; i < columns.size(); ++i) {
        manager.setColumnStyle(m_first + i, columns[i]);
    }
    for (int i = 0; i < rows.size(); ++i) {
        manager.setRowStyle(m_first + i, rows[i]);
    }
    m_document->markContentsDirty(table->firstPosition(), table->lastPosition() - table->firstPosition());
}
