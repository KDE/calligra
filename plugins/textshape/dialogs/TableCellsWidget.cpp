// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableCellsWidget.h"

#include "TableTool.h"

#include <KoCanvasBase.h>
#include <KoCanvasResourceManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoTextEditor.h>
#include <KoUnitDoubleSpinBox.h>

#include <KLocalizedString>

#include <QButtonGroup>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QTextTable>
#include <QToolButton>

#include <tuple>

using namespace Qt::StringLiterals;

namespace
{
KoUnitDoubleSpinBox *lengthEditor(TableTool *tool, const QString &toolTip, QWidget *parent)
{
    auto *editor = new KoUnitDoubleSpinBox(parent);
    editor->setUnit(tool->canvas()->unit());
    editor->setMinMaxStep(0, 10000, 1);
    editor->setKeyboardTracking(false);
    editor->setToolTip(toolTip);
    return editor;
}

KoUnitDoubleSpinBox *sizeEditor(TableTool *tool, const QString &toolTip, QWidget *parent)
{
    auto *editor = lengthEditor(tool, toolTip, parent);
    // 0 is the minimum, so it shows this text instead.
    editor->setSpecialValueText(i18nc("@item:valuesuffix table size", "Automatic"));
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
    , m_verticalAlignment(new QButtonGroup(this))
    , m_alignmentButtons(new QWidget(this))
    , m_padding(lengthEditor(tool, i18nc("@info:tooltip", "Space between the cell border and its content"), this))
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

    auto *alignment = new QHBoxLayout(m_alignmentButtons);
    alignment->setContentsMargins({});
    const std::initializer_list<std::tuple<Qt::Alignment, const char *, QString>> alignments = {
        {Qt::AlignTop, "align-vertical-top", i18nc("@info:tooltip", "Align to top")},
        {Qt::AlignVCenter, "align-vertical-center", i18nc("@info:tooltip", "Center vertically")},
        {Qt::AlignBottom, "align-vertical-bottom", i18nc("@info:tooltip", "Align to bottom")},
    };
    for (const auto &[value, icon, toolTip] : alignments) {
        auto *button = new QToolButton(m_alignmentButtons);
        button->setIcon(QIcon::fromTheme(QLatin1StringView(icon)));
        button->setToolTip(toolTip);
        button->setCheckable(true);
        button->setAutoRaise(true);
        m_verticalAlignment->addButton(button, int(value));
        alignment->addWidget(button);
    }
    alignment->addStretch();
    layout->addRow(i18nc("@label", "Vertical alignment:"), m_alignmentButtons);
    layout->addRow(i18nc("@label:spinbox", "Padding:"), m_padding);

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
    connect(m_verticalAlignment, &QButtonGroup::idClicked, this, [this](int alignment) {
        if (m_tool->editor()) {
            m_tool->editor()->setTableCellVerticalAlignment(Qt::Alignment(alignment));
            Q_EMIT doneWithFocus();
        }
    });
    connect(m_padding, &KoUnitDoubleSpinBox::valueChangedPt, this, [this](qreal padding) {
        if (!m_updating && m_tool->editor()) {
            m_tool->editor()->setTableCellPadding(padding);
        }
    });
    connect(tool->canvas()->resourceManager(), &KoCanvasResourceManager::canvasResourceChanged, this, [this](int key, const QVariant &value) {
        if (key == KoCanvasResourceManager::Unit) {
            for (auto *editor : {m_columnWidth, m_rowHeight, m_padding}) {
                editor->setUnit(value.value<KoUnit>());
            }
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
    const QTextTableCell cell = table ? table->cellAt(editor->position()) : QTextTableCell();
    const bool cellEditable = editable && !KoTableColumnAndRowStyleManager::isProtected(table, cell);
    m_alignmentButtons->setEnabled(cellEditable);
    m_padding->setEnabled(cellEditable);
    if (!table) {
        return;
    }

    m_updating = true;
    const KoTableCellStyle cellStyle(cell.format().toTableCellFormat());
    if (auto *button = m_verticalAlignment->button(int(cellStyle.alignment() & Qt::AlignVertical_Mask))) {
        button->setChecked(true);
    }
    m_padding->changeValue(cellStyle.topPadding());
    const auto manager = table->format().property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
    const KoTableColumnStyle column = manager.columnStyle(cell.column());
    m_columnWidth->changeValue(column.hasProperty(KoTableColumnStyle::ColumnWidth) ? column.columnWidth() : 0);
    const KoTableRowStyle row = manager.rowStyle(cell.row());
    m_rowHeight->changeValue(row.hasProperty(KoTableRowStyle::MinimumRowHeight) ? row.minimumRowHeight()
                                 : row.hasProperty(KoTableRowStyle::RowHeight)  ? row.rowHeight()
                                                                                : 0);
    m_updating = false;
}
