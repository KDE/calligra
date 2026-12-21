// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableGeometryWidget.h"

#include "TableTool.h"

#include <KoCanvasBase.h>
#include <KoCanvasResourceManager.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoTextEditor.h>
#include <KoUnitDoubleSpinBox.h>

#include <KLocalizedString>

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTextTable>
#include <QToolButton>

#include <tuple>

using namespace Qt::StringLiterals;

namespace
{
enum WidthMode {
    FullWidth,
    PercentWidth,
    FixedWidth
};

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
}

TableGeometryWidget::TableGeometryWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_widthMode(new QComboBox(this))
    , m_percentWidth(new QDoubleSpinBox(this))
    , m_fixedWidth(lengthEditor(tool, i18nc("@info:tooltip", "Width of the table"), this))
    , m_alignment(new QButtonGroup(this))
    , m_alignmentButtons(new QWidget(this))
    , m_spacingAbove(lengthEditor(tool, i18nc("@info:tooltip", "Space above the table"), this))
    , m_spacingBelow(lengthEditor(tool, i18nc("@info:tooltip", "Space below the table"), this))
    , m_columnWidth(sizeEditor(tool, i18nc("@info:tooltip", "Width of the selected columns"), this))
    , m_rowHeight(sizeEditor(tool, i18nc("@info:tooltip", "Minimum height of the selected rows"), this))
{
    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});

    m_widthMode->addItem(i18nc("@item:inlistbox table width", "Full width"), FullWidth);
    m_widthMode->addItem(i18nc("@item:inlistbox table width", "Percentage"), PercentWidth);
    m_widthMode->addItem(i18nc("@item:inlistbox table width", "Fixed"), FixedWidth);
    m_percentWidth->setRange(1, 100);
    m_percentWidth->setSuffix(i18nc("@item:valuesuffix percent", " %"));
    m_percentWidth->setKeyboardTracking(false);
    m_percentWidth->setToolTip(i18nc("@info:tooltip", "Width of the table, as a share of the text area"));
    auto *width = new QHBoxLayout;
    width->addWidget(m_widthMode);
    width->addWidget(m_percentWidth, 1);
    width->addWidget(m_fixedWidth, 1);
    layout->addRow(i18nc("@label:listbox", "Width:"), width);

    auto *alignment = new QHBoxLayout(m_alignmentButtons);
    alignment->setContentsMargins({});
    const std::tuple<Qt::Alignment, const char *, QString> alignments[] = {
        {Qt::AlignLeft, "align-horizontal-left", i18nc("@info:tooltip", "Align table to the left")},
        {Qt::AlignHCenter, "align-horizontal-center", i18nc("@info:tooltip", "Center table")},
        {Qt::AlignRight, "align-horizontal-right", i18nc("@info:tooltip", "Align table to the right")},
    };
    for (const auto &[value, icon, toolTip] : alignments) {
        auto *button = new QToolButton(m_alignmentButtons);
        button->setIcon(QIcon::fromTheme(QLatin1StringView(icon)));
        button->setToolTip(toolTip);
        button->setCheckable(true);
        button->setAutoRaise(true);
        m_alignment->addButton(button, int(value));
        alignment->addWidget(button);
    }
    alignment->addStretch();
    layout->addRow(i18nc("@label", "Alignment:"), m_alignmentButtons);

    layout->addRow(i18nc("@label:spinbox", "Spacing above:"), m_spacingAbove);
    layout->addRow(i18nc("@label:spinbox", "Spacing below:"), m_spacingBelow);

    auto *columnWidth = new QHBoxLayout;
    columnWidth->addWidget(m_columnWidth, 1);
    auto *distribute = new QToolButton(this);
    distribute->setDefaultAction(tool->action(u"distribute_tablecolumns"_s));
    distribute->setAutoRaise(true);
    columnWidth->addWidget(distribute);
    layout->addRow(i18nc("@label:spinbox", "Column width:"), columnWidth);
    layout->addRow(i18nc("@label:spinbox", "Row height:"), m_rowHeight);

    connect(m_widthMode, &QComboBox::currentIndexChanged, this, [this] {
        updateWidthEditors();
        apply();
    });
    connect(m_percentWidth, &QDoubleSpinBox::valueChanged, this, &TableGeometryWidget::apply);
    connect(m_alignment, &QButtonGroup::idClicked, this, [this] {
        apply();
        Q_EMIT doneWithFocus();
    });
    for (auto *editor : {m_fixedWidth, m_spacingAbove, m_spacingBelow}) {
        connect(editor, &KoUnitDoubleSpinBox::valueChangedPt, this, &TableGeometryWidget::apply);
    }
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
    connect(distribute, &QToolButton::clicked, this, [this] {
        updateFromTable();
        Q_EMIT doneWithFocus();
    });
    connect(tool->canvas()->resourceManager(), &KoCanvasResourceManager::canvasResourceChanged, this, [this](int key, const QVariant &value) {
        if (key == KoCanvasResourceManager::Unit) {
            for (auto *editor : {m_fixedWidth, m_spacingAbove, m_spacingBelow, m_columnWidth, m_rowHeight}) {
                editor->setUnit(value.value<KoUnit>());
            }
        }
    });
    connect(tool, &TextTool::blockChanged, this, &TableGeometryWidget::updateFromTable);
    updateFromTable();
}

void TableGeometryWidget::updateFromTable()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    setEnabled(table && !KoTableColumnAndRowStyleManager::isProtected(table));
    if (!table) {
        return;
    }

    m_updating = true;
    const QTextTableFormat format = table->format();
    const QTextLength length = format.width();
    if (length.rawValue() == 0 || format.alignment() == Qt::AlignJustify) {
        m_widthMode->setCurrentIndex(FullWidth);
        m_percentWidth->setValue(100);
    } else if (length.type() == QTextLength::PercentageLength) {
        m_widthMode->setCurrentIndex(PercentWidth);
        m_percentWidth->setValue(length.rawValue());
    } else {
        m_widthMode->setCurrentIndex(FixedWidth);
        m_fixedWidth->changeValue(length.rawValue());
    }
    if (auto *button = m_alignment->button(int(format.alignment() & Qt::AlignHorizontal_Mask))) {
        button->setChecked(true);
    } else {
        m_alignment->button(int(Qt::AlignLeft))->setChecked(true);
    }
    m_spacingAbove->changeValue(format.topMargin());
    m_spacingBelow->changeValue(format.bottomMargin());

    const QTextTableCell cell = table->cellAt(editor->position());
    const auto manager = format.property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
    const KoTableColumnStyle column = manager.columnStyle(cell.column());
    m_columnWidth->changeValue(column.hasProperty(KoTableColumnStyle::ColumnWidth) ? column.columnWidth() : 0);
    const KoTableRowStyle row = manager.rowStyle(cell.row());
    m_rowHeight->changeValue(row.hasProperty(KoTableRowStyle::MinimumRowHeight) ? row.minimumRowHeight()
                                 : row.hasProperty(KoTableRowStyle::RowHeight)  ? row.rowHeight()
                                                                                : 0);
    updateWidthEditors();
    m_updating = false;
}

void TableGeometryWidget::updateWidthEditors()
{
    const int mode = m_widthMode->currentData().toInt();
    m_percentWidth->setVisible(mode == PercentWidth);
    m_fixedWidth->setVisible(mode == FixedWidth);
    m_alignmentButtons->setEnabled(mode != FullWidth);
}

void TableGeometryWidget::apply()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    if (m_updating || !table) {
        return;
    }

    QTextTableFormat format = table->format();
    const Qt::Alignment alignment(m_alignment->checkedId() > 0 ? m_alignment->checkedId() : int(Qt::AlignLeft));
    switch (m_widthMode->currentData().toInt()) {
    case FullWidth:
        format.setWidth(QTextLength(QTextLength::PercentageLength, 100));
        format.setAlignment(Qt::AlignJustify);
        break;
    case PercentWidth:
        format.setWidth(QTextLength(QTextLength::PercentageLength, m_percentWidth->value()));
        format.setAlignment(alignment);
        break;
    default:
        format.setWidth(QTextLength(QTextLength::FixedLength, m_fixedWidth->value()));
        format.setAlignment(alignment);
        break;
    }
    format.setTopMargin(m_spacingAbove->value());
    format.setBottomMargin(m_spacingBelow->value());
    if (format != table->format()) {
        editor->setTableFormat(format);
    }
}

TableNameWidget::TableNameWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_name(new QLineEdit(this))
{
    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});
    layout->addRow(i18nc("@label:textbox", "Name:"), m_name);

    connect(m_name, &QLineEdit::editingFinished, this, [this] {
        KoTextEditor *editor = m_tool->editor();
        const QTextTable *table = editor ? editor->currentTable() : nullptr;
        if (!table || m_name->text() == table->format().stringProperty(KoTableStyle::TableName)) {
            return;
        }
        QTextTableFormat format = table->format();
        if (m_name->text().isEmpty()) {
            format.clearProperty(KoTableStyle::TableName);
        } else {
            format.setProperty(KoTableStyle::TableName, m_name->text());
        }
        editor->setTableFormat(format);
    });
    connect(tool, &TextTool::blockChanged, this, &TableNameWidget::updateFromTable);
    updateFromTable();
}

void TableNameWidget::updateFromTable()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    setEnabled(table && !KoTableColumnAndRowStyleManager::isProtected(table));
    if (table) {
        m_name->setText(table->format().stringProperty(KoTableStyle::TableName));
    }
}
