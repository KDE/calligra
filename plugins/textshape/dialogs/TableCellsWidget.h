// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <QWidget>

class KoUnitDoubleSpinBox;
class TableTool;

/// Size and fill of the table cells under the cursor.
class TableCellsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TableCellsWidget(TableTool *tool, QWidget *parent = nullptr);

Q_SIGNALS:
    void doneWithFocus();

private:
    void updateFromTable();

    TableTool *const m_tool;
    KoUnitDoubleSpinBox *m_columnWidth;
    KoUnitDoubleSpinBox *m_rowHeight;
    bool m_updating = false;
};
