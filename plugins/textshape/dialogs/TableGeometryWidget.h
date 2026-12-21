// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <QWidget>

class KoUnitDoubleSpinBox;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class TableTool;

/// Name, width, alignment and spacing of the table under the cursor.
class TablePropertiesWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TablePropertiesWidget(TableTool *tool, QWidget *parent = nullptr);

Q_SIGNALS:
    void doneWithFocus();

private:
    void updateFromTable();
    void updateWidthEditors();
    void apply();

    TableTool *const m_tool;
    QLineEdit *m_name;
    QComboBox *m_widthMode;
    QDoubleSpinBox *m_percentWidth;
    KoUnitDoubleSpinBox *m_fixedWidth;
    QComboBox *m_alignment;
    KoUnitDoubleSpinBox *m_spacingAbove;
    KoUnitDoubleSpinBox *m_spacingBelow;
    bool m_updating = false;
};
