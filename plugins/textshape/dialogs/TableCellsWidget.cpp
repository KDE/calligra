// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableCellsWidget.h"

#include "TableTool.h"

#include <KoCanvasBase.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoTextEditor.h>
#include <KoUnitDoubleSpinBox.h>

#include <KLocalizedString>

#include <QFormLayout>
#include <QHBoxLayout>
#include <QTextTable>
#include <QToolButton>

using namespace Qt::StringLiterals;

namespace
{
KoUnitDoubleSpinBox *sizeEditor(TableTool *tool, const QString &toolTip, QWidget *parent)
{
    auto *editor = new KoUnitDoubleSpinBox(parent);
    editor->setUnit(tool->canvas()->unit());
    editor->setMinMaxStep(0, 10000, 1);
    // 0 is the minimum, so it shows this text instead.
    editor->setSpecialValueText(i18nc("@item:valuesuffix table size", "Automatic"));
    editor->setKeyboardTracking(false);
    editor->setToolTip(toolTip);
    return editor;
}

QToolButton *actionButton(TableTool *tool, const QString &name, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setDefaultAction(tool->action(name));
    button->setAutoRaise(true);
    return button;
}
}

TableCellsWidget::TableCellsWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_columnWidth(sizeEditor(tool, i18nc("@info:tooltip", "Width of the selected columns"), this))
    , m_rowHeight(sizeEditor(tool, i18nc("@info:tooltip", "Minimum height of the selected rows"), this))
{
    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});

    auto *width = new QHBoxLayout;
    width->addWidget(m_columnWidth, 1);
    auto *distribute = actionButton(tool, u"distribute_tablecolumns"_s, this);
    width->addWidget(distribute);
    layout->addRow(i18nc("@label:spinbox", "Column width:"), width);
    layout->addRow(i18nc("@label:spinbox", "Row height:"), m_rowHeight);

    auto *background = actionButton(tool, u"table_cellbackground"_s, this);
    background->setPopupMode(QToolButton::MenuButtonPopup);
    layout->addRow(i18nc("@label", "Background:"), background);

    connect(m_columnWidth, &KoUnitDoubleSpinBox::valueChangedPt, this, [this](qreal width) {
        if (!m_updating && m_tool->editor()) {
            m_tool->editor()->setTableColumnWidth(width);
        }
    });
    connect(m_rowHeight, &KoUnitDoubleSpinBox::valueChangedPt, this, [this](qreal height) {
        if (!m_updating && m_tool->editor()) {
            m_tool->editor()->setTableRowHeight(height);
        }
    });
    for (auto *button : {distribute, background}) {
        connect(button, &QToolButton::clicked, this, &TableCellsWidget::doneWithFocus);
    }
    connect(distribute, &QToolButton::clicked, this, &TableCellsWidget::updateFromTable);
    connect(tool, &TextTool::blockChanged, this, &TableCellsWidget::updateFromTable);
    updateFromTable();
}

void TableCellsWidget::updateFromTable()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    const bool editable = table && !KoTableColumnAndRowStyleManager::isProtected(table);
    m_columnWidth->setEnabled(editable);
    m_rowHeight->setEnabled(editable);
    if (!table) {
        return;
    }

    m_updating = true;
    const QTextTableCell cell = table->cellAt(editor->position());
    const auto manager = table->format().property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
    const KoTableColumnStyle column = manager.columnStyle(cell.column());
    m_columnWidth->changeValue(column.hasProperty(KoTableColumnStyle::ColumnWidth) ? column.columnWidth() : 0);
    const KoTableRowStyle row = manager.rowStyle(cell.row());
    m_rowHeight->changeValue(row.hasProperty(KoTableRowStyle::MinimumRowHeight) ? row.minimumRowHeight()
                                 : row.hasProperty(KoTableRowStyle::RowHeight)  ? row.rowHeight()
                                                                                : 0);
    m_updating = false;
}
