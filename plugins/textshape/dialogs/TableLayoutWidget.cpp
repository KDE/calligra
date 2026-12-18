// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableLayoutWidget.h"

#include "TableTool.h"

#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoText.h>
#include <KoTextEditor.h>

#include <KLocalizedString>

#include <QCheckBox>
#include <QFormLayout>
#include <QSpinBox>
#include <QTextTable>

TableLayoutWidget::TableLayoutWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_headingRows(new QSpinBox(this))
    , m_mayBreak(new QCheckBox(i18nc("@option:check", "Allow table to split across pages"), this))
    , m_keepRowTogether(new QCheckBox(i18nc("@option:check", "Keep row on one page"), this))
    , m_pageBreak(new QCheckBox(i18nc("@option:check", "Start table on a new page"), this))
{
    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});
    m_headingRows->setToolTip(i18nc("@info:tooltip", "Rows at the top of the table that are repeated on each page"));
    layout->addRow(i18nc("@label:spinbox", "Heading rows:"), m_headingRows);
    layout->addRow(m_mayBreak);
    layout->addRow(m_keepRowTogether);
    layout->addRow(m_pageBreak);

    connect(m_headingRows, &QSpinBox::valueChanged, this, [this](int rows) {
        if (!m_updating && m_tool->editor()) {
            m_tool->editor()->setTableHeadingRows(rows);
            updateFromTable();
        }
    });
    connect(m_mayBreak, &QCheckBox::toggled, this, [this](bool checked) {
        if (!m_updating && m_tool->editor()) {
            m_tool->editor()->setTableMayBreakBetweenRows(checked);
            Q_EMIT doneWithFocus();
        }
    });
    connect(m_keepRowTogether, &QCheckBox::toggled, this, [this](bool checked) {
        if (!m_updating && m_tool->editor()) {
            m_tool->editor()->setTableRowsKeepTogether(checked);
            Q_EMIT doneWithFocus();
        }
    });
    connect(m_pageBreak, &QCheckBox::toggled, this, [this](bool checked) {
        KoTextEditor *editor = m_tool->editor();
        if (m_updating || !editor || !editor->currentTable()) {
            return;
        }
        QTextTableFormat format = editor->currentTable()->format();
        if (checked) {
            format.setProperty(KoTableStyle::BreakBefore, KoText::PageBreak);
        } else {
            format.clearProperty(KoTableStyle::BreakBefore);
        }
        editor->setTableFormat(format);
        Q_EMIT doneWithFocus();
    });
    connect(tool, &TextTool::blockChanged, this, &TableLayoutWidget::updateFromTable);
    updateFromTable();
}

void TableLayoutWidget::updateFromTable()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    setEnabled(table && !KoTableColumnAndRowStyleManager::isProtected(table));
    if (!table) {
        return;
    }

    m_updating = true;
    const QTextTableFormat format = table->format();
    m_headingRows->setRange(0, table->rows());
    m_headingRows->setValue(format.intProperty(KoTableStyle::NumberHeadingRows));
    m_mayBreak->setChecked(!format.hasProperty(KoTableStyle::MayBreakBetweenRows) || format.boolProperty(KoTableStyle::MayBreakBetweenRows));
    const int row = table->cellAt(editor->position()).row();
    const auto manager = format.property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
    m_keepRowTogether->setChecked(manager.rowStyle(row).keepTogether());
    m_pageBreak->setChecked(format.intProperty(KoTableStyle::BreakBefore) == KoText::PageBreak);
    m_updating = false;
}
