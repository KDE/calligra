// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <QWidget>

class QCheckBox;
class QSpinBox;
class TableTool;

/// How the table under the cursor flows across pages.
class TableLayoutWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TableLayoutWidget(TableTool *tool, QWidget *parent = nullptr);

Q_SIGNALS:
    void doneWithFocus();

private:
    void updateFromTable();

    TableTool *const m_tool;
    QSpinBox *m_headingRows;
    QCheckBox *m_mayBreak;
    QCheckBox *m_keepRowTogether;
    QCheckBox *m_pageBreak;
    bool m_updating = false;
};
