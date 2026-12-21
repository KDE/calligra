// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <QWidget>

class KoUnitDoubleSpinBox;
class QButtonGroup;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class TableTool;

/// Size and placement of the table under the cursor, and of its columns and rows.
class TableGeometryWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TableGeometryWidget(TableTool *tool, QWidget *parent = nullptr);

Q_SIGNALS:
    void doneWithFocus();

private:
    void updateFromTable();
    void updateWidthEditors();
    void apply();

    TableTool *const m_tool;
    QComboBox *m_widthMode;
    QDoubleSpinBox *m_percentWidth;
    KoUnitDoubleSpinBox *m_fixedWidth;
    QButtonGroup *m_alignment;
    QWidget *m_alignmentButtons;
    KoUnitDoubleSpinBox *m_spacingAbove;
    KoUnitDoubleSpinBox *m_spacingBelow;
    KoUnitDoubleSpinBox *m_columnWidth;
    KoUnitDoubleSpinBox *m_rowHeight;
    bool m_updating = false;
};

/// Name of the table under the cursor.
class TableNameWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TableNameWidget(TableTool *tool, QWidget *parent = nullptr);

private:
    void updateFromTable();

    TableTool *const m_tool;
    QLineEdit *m_name;
};
