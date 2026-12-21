// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TablePropertiesWidget.h"

#include "TableTool.h"

#include <KoCanvasBase.h>
#include <KoCanvasResourceManager.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableStyle.h>
#include <KoTextEditor.h>
#include <KoUnitDoubleSpinBox.h>

#include <KLocalizedString>

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTextTable>

namespace
{
enum WidthMode {
    FullWidth,
    PercentWidth,
    FixedWidth
};

KoUnitDoubleSpinBox *lengthEditor(TableTool *tool, QWidget *parent)
{
    auto *editor = new KoUnitDoubleSpinBox(parent);
    editor->setUnit(tool->canvas()->unit());
    editor->setMinMaxStep(0, 10000, 1);
    editor->setKeyboardTracking(false);
    return editor;
}
}

TablePropertiesWidget::TablePropertiesWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_name(new QLineEdit(this))
    , m_widthMode(new QComboBox(this))
    , m_percentWidth(new QDoubleSpinBox(this))
    , m_fixedWidth(lengthEditor(tool, this))
    , m_alignment(new QComboBox(this))
    , m_spacingAbove(lengthEditor(tool, this))
    , m_spacingBelow(lengthEditor(tool, this))
{
    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});
    layout->addRow(i18nc("@label:textbox", "Name:"), m_name);

    m_widthMode->addItem(i18nc("@item:inlistbox table width", "Full width"), FullWidth);
    m_widthMode->addItem(i18nc("@item:inlistbox table width", "Percentage"), PercentWidth);
    m_widthMode->addItem(i18nc("@item:inlistbox table width", "Fixed"), FixedWidth);
    m_percentWidth->setRange(1, 100);
    m_percentWidth->setSuffix(i18nc("@item:valuesuffix percent", " %"));
    m_percentWidth->setKeyboardTracking(false);
    auto *width = new QHBoxLayout;
    width->addWidget(m_widthMode);
    width->addWidget(m_percentWidth, 1);
    width->addWidget(m_fixedWidth, 1);
    layout->addRow(i18nc("@label:listbox", "Width:"), width);

    m_alignment->addItem(i18nc("@item:inlistbox table alignment", "Left"), int(Qt::AlignLeft));
    m_alignment->addItem(i18nc("@item:inlistbox table alignment", "Center"), int(Qt::AlignHCenter));
    m_alignment->addItem(i18nc("@item:inlistbox table alignment", "Right"), int(Qt::AlignRight));
    layout->addRow(i18nc("@label:listbox", "Alignment:"), m_alignment);
    layout->addRow(i18nc("@label:spinbox", "Spacing above:"), m_spacingAbove);
    layout->addRow(i18nc("@label:spinbox", "Spacing below:"), m_spacingBelow);

    connect(m_name, &QLineEdit::editingFinished, this, &TablePropertiesWidget::apply);
    connect(m_widthMode, &QComboBox::currentIndexChanged, this, [this] {
        updateWidthEditors();
        apply();
    });
    connect(m_percentWidth, &QDoubleSpinBox::valueChanged, this, &TablePropertiesWidget::apply);
    connect(m_alignment, &QComboBox::currentIndexChanged, this, &TablePropertiesWidget::apply);
    for (auto *editor : {m_fixedWidth, m_spacingAbove, m_spacingBelow}) {
        connect(editor, &KoUnitDoubleSpinBox::valueChangedPt, this, &TablePropertiesWidget::apply);
    }
    connect(tool->canvas()->resourceManager(), &KoCanvasResourceManager::canvasResourceChanged, this, [this](int key, const QVariant &value) {
        if (key == KoCanvasResourceManager::Unit) {
            for (auto *editor : {m_fixedWidth, m_spacingAbove, m_spacingBelow}) {
                editor->setUnit(value.value<KoUnit>());
            }
        }
    });
    connect(tool, &TextTool::blockChanged, this, &TablePropertiesWidget::updateFromTable);
    updateFromTable();
}

void TablePropertiesWidget::updateFromTable()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    setEnabled(table && !KoTableColumnAndRowStyleManager::isProtected(table));
    if (!table) {
        return;
    }

    m_updating = true;
    const QTextTableFormat format = table->format();
    m_name->setText(format.stringProperty(KoTableStyle::TableName));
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
    m_alignment->setCurrentIndex(qMax(0, m_alignment->findData(int(format.alignment() & Qt::AlignHorizontal_Mask))));
    m_spacingAbove->changeValue(format.topMargin());
    m_spacingBelow->changeValue(format.bottomMargin());
    updateWidthEditors();
    m_updating = false;
}

void TablePropertiesWidget::updateWidthEditors()
{
    const int mode = m_widthMode->currentData().toInt();
    m_percentWidth->setVisible(mode == PercentWidth);
    m_fixedWidth->setVisible(mode == FixedWidth);
    m_alignment->setEnabled(mode != FullWidth);
}

void TablePropertiesWidget::apply()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    if (m_updating || !table) {
        return;
    }

    QTextTableFormat format = table->format();
    if (m_name->text().isEmpty()) {
        format.clearProperty(KoTableStyle::TableName);
    } else {
        format.setProperty(KoTableStyle::TableName, m_name->text());
    }
    switch (m_widthMode->currentData().toInt()) {
    case FullWidth:
        format.setWidth(QTextLength(QTextLength::PercentageLength, 100));
        format.setAlignment(Qt::AlignJustify);
        break;
    case PercentWidth:
        format.setWidth(QTextLength(QTextLength::PercentageLength, m_percentWidth->value()));
        format.setAlignment(Qt::Alignment(m_alignment->currentData().toInt()));
        break;
    default:
        format.setWidth(QTextLength(QTextLength::FixedLength, m_fixedWidth->value()));
        format.setAlignment(Qt::Alignment(m_alignment->currentData().toInt()));
        break;
    }
    format.setTopMargin(m_spacingAbove->value());
    format.setBottomMargin(m_spacingBelow->value());
    if (format != table->format()) {
        editor->setTableFormat(format);
    }
}
