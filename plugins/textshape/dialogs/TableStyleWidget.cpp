// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableStyleWidget.h"

#include "TableTool.h"

#include <KoStyleManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableStyle.h>
#include <KoTextDocument.h>
#include <KoTextEditor.h>
#include <KoTextTableTemplate.h>

#include <KLocalizedString>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QPainter>
#include <QTextTable>

using namespace Qt::StringLiterals;

namespace
{
constexpr QSize previewSize(48, 32);
constexpr int previewRows = 4;
constexpr int previewColumns = 5;

struct Edge {
    qreal width = 0;
    QColor color;
};

struct CellLook {
    QColor background;
    Edge top, bottom, left, right;
};

KoTableCellStyle *cellStyle(KoStyleManager *manager, const QString &name, const CellLook &look)
{
    auto *style = new KoTableCellStyle;
    style->setName(name);
    if (look.background.isValid()) {
        style->setBackground(look.background);
    }
    const std::pair<KoBorder::BorderSide, Edge> edges[] = {
        {KoBorder::TopBorder, look.top},
        {KoBorder::BottomBorder, look.bottom},
        {KoBorder::LeftBorder, look.left},
        {KoBorder::RightBorder, look.right},
    };
    for (const auto &[side, edge] : edges) {
        style->setEdge(side, edge.width > 0 ? KoBorder::BorderSolid : KoBorder::BorderNone, edge.width, edge.color);
    }
    manager->add(style);
    return style;
}

/// A banded template: a colored header, a lighter band and thin rules between rows.
void addBandedTemplate(KoStyleManager *manager, const QString &name, const QColor &header, const QColor &band, const QColor &rule, bool grid)
{
    const Edge thin{0.5, rule};
    const Edge strong{1.5, rule};
    const Edge side = grid ? thin : Edge{};
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(name);
    tableTemplate->setBody(cellStyle(manager, name + u" Body"_s, {{}, thin, thin, side, side})->styleId());
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {header, strong, strong, side, side})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, strong, strong, side, side})->styleId());
    tableTemplate->setFirstColumn(cellStyle(manager, name + u" First Column"_s, {band, thin, thin, side, side})->styleId());
    tableTemplate->setLastColumn(cellStyle(manager, name + u" Last Column"_s, {band, thin, thin, side, side})->styleId());
    tableTemplate->setEvenRows(cellStyle(manager, name + u" Band"_s, {band, thin, thin, side, side})->styleId());
    tableTemplate->setEvenColumns(cellStyle(manager, name + u" Column Band"_s, {band, thin, thin, side, side})->styleId());
    manager->add(tableTemplate);
}

void addBuiltInTemplates(KoStyleManager *manager)
{
    addBandedTemplate(manager, i18nc("table style", "Grid"), QColor(0xe6, 0xe6, 0xe6), QColor(0xf5, 0xf5, 0xf5), Qt::black, true);
    addBandedTemplate(manager, i18nc("table style", "Blue"), QColor(0xb4, 0xc7, 0xe7), QColor(0xda, 0xe3, 0xf3), QColor(0x2f, 0x55, 0x97), false);
    addBandedTemplate(manager, i18nc("table style", "Green"), QColor(0xc5, 0xe0, 0xb3), QColor(0xe2, 0xef, 0xd9), QColor(0x53, 0x81, 0x35), false);
    addBandedTemplate(manager, i18nc("table style", "Orange"), QColor(0xf7, 0xca, 0xac), QColor(0xfb, 0xe4, 0xd5), QColor(0xc5, 0x5a, 0x11), false);
    addBandedTemplate(manager, i18nc("table style", "Gray"), QColor(0xd9, 0xd9, 0xd9), QColor(0xf2, 0xf2, 0xf2), QColor(0x80, 0x80, 0x80), true);

    // Rules above and below the header and at the bottom only.
    const QString name = i18nc("table style", "Minimal");
    const Edge rule{1.5, Qt::black};
    const Edge hairline{0.5, QColor(0xbf, 0xbf, 0xbf)};
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(name);
    tableTemplate->setBody(cellStyle(manager, name + u" Body"_s, {{}, {}, hairline, {}, {}})->styleId());
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {{}, rule, Edge{0.75, Qt::black}, {}, {}})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, Edge{0.75, Qt::black}, rule, {}, {}})->styleId());
    manager->add(tableTemplate);
}

/// Copy a template and its cell styles into another style manager, unless one of that name exists.
int importTemplate(const KoTextTableTemplate *source, KoStyleManager *from, KoStyleManager *to)
{
    if (KoTextTableTemplate *existing = to->tableTemplate(source->name())) {
        return existing->styleId();
    }
    const auto copyStyle = [from, to](int styleId) {
        KoTableCellStyle *style = styleId ? from->tableCellStyle(styleId) : nullptr;
        if (!style) {
            return 0;
        }
        KoTableCellStyle *copy = style->clone();
        to->add(copy);
        return copy->styleId();
    };
    auto *copy = new KoTextTableTemplate;
    copy->setName(source->name());
    const std::pair<int (KoTextTableTemplate::*)() const, void (KoTextTableTemplate::*)(int)> parts[] = {
        {&KoTextTableTemplate::body, &KoTextTableTemplate::setBody},
        {&KoTextTableTemplate::background, &KoTextTableTemplate::setBackground},
        {&KoTextTableTemplate::firstRow, &KoTextTableTemplate::setFirstRow},
        {&KoTextTableTemplate::lastRow, &KoTextTableTemplate::setLastRow},
        {&KoTextTableTemplate::firstColumn, &KoTextTableTemplate::setFirstColumn},
        {&KoTextTableTemplate::lastColumn, &KoTextTableTemplate::setLastColumn},
        {&KoTextTableTemplate::evenRows, &KoTextTableTemplate::setEvenRows},
        {&KoTextTableTemplate::oddRows, &KoTextTableTemplate::setOddRows},
        {&KoTextTableTemplate::evenColumns, &KoTextTableTemplate::setEvenColumns},
        {&KoTextTableTemplate::oddColumns, &KoTextTableTemplate::setOddColumns},
    };
    for (const auto &[get, set] : parts) {
        if (const int styleId = copyStyle((source->*get)())) {
            (copy->*set)(styleId);
        }
    }
    to->add(copy);
    return copy->styleId();
}

QIcon preview(const KoTextTableTemplate *tableTemplate, KoStyleManager *manager, const QTextTableFormat &flags, qreal devicePixelRatio)
{
    QPixmap pixmap(previewSize * devicePixelRatio);
    pixmap.setDevicePixelRatio(devicePixelRatio);
    pixmap.fill(Qt::white);
    QPainter painter(&pixmap);
    const qreal cellWidth = qreal(previewSize.width() - 1) / previewColumns;
    const qreal cellHeight = qreal(previewSize.height() - 1) / previewRows;
    for (int row = 0; row < previewRows; ++row) {
        for (int column = 0; column < previewColumns; ++column) {
            const QRectF rect(0.5 + column * cellWidth, 0.5 + row * cellHeight, cellWidth, cellHeight);
            const int styleId = tableTemplate ? tableTemplate->cellStyleId(flags, row, column, previewRows, previewColumns) : 0;
            const KoTableCellStyle *style = styleId ? manager->tableCellStyle(styleId) : nullptr;
            if (!style) {
                // No template: the plain grid of a new table.
                painter.setPen(QPen(Qt::black, 1));
                painter.drawRect(rect);
                continue;
            }
            painter.fillRect(rect, style->background());
            const std::pair<KoBorder::BorderSide, QLineF> edges[] = {
                {KoBorder::TopBorder, {rect.topLeft(), rect.topRight()}},
                {KoBorder::BottomBorder, {rect.bottomLeft(), rect.bottomRight()}},
                {KoBorder::LeftBorder, {rect.topLeft(), rect.bottomLeft()}},
                {KoBorder::RightBorder, {rect.topRight(), rect.bottomRight()}},
            };
            for (const auto &[side, line] : edges) {
                const QPen pen = style->getEdge(side).outerPen;
                if (pen.widthF() > 0 && pen.style() != Qt::NoPen) {
                    painter.setPen(QPen(pen.color(), pen.widthF() > 1 ? 2 : 1));
                    painter.drawLine(line);
                }
            }
        }
    }
    return QIcon(pixmap);
}
}

TableStyleWidget::TableStyleWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_builtIns(new KoStyleManager(this))
    , m_style(new QComboBox(this))
{
    addBuiltInTemplates(m_builtIns);

    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});
    m_style->setIconSize(previewSize);
    layout->addRow(i18nc("@label:listbox", "Style:"), m_style);

    auto *options = new QGridLayout;
    const std::pair<int, QString> optionTexts[] = {
        {KoTableStyle::UseFirstRowStyles, i18nc("@option:check table style", "Header row")},
        {KoTableStyle::UseFirstColumnStyles, i18nc("@option:check table style", "First column")},
        {KoTableStyle::UseLastRowStyles, i18nc("@option:check table style", "Total row")},
        {KoTableStyle::UseLastColumnStyles, i18nc("@option:check table style", "Last column")},
        {KoTableStyle::UseBandingRowStyles, i18nc("@option:check table style", "Banded rows")},
        {KoTableStyle::UseBandingColumnStyles, i18nc("@option:check table style", "Banded columns")},
    };
    for (const auto &[property, text] : optionTexts) {
        auto *option = new QCheckBox(text, this);
        options->addWidget(option, m_options.size() / 2, m_options.size() % 2);
        m_options.append({property, option});
        connect(option, &QCheckBox::toggled, this, [this, property](bool enabled) {
            applyOption(property, enabled);
        });
    }
    layout->addRow(options);

    connect(m_style, &QComboBox::activated, this, &TableStyleWidget::applyStyle);
    connect(tool, &TextTool::blockChanged, this, &TableStyleWidget::updateFromTable);
    updateFromTable();
}

KoStyleManager *TableStyleWidget::documentStyleManager() const
{
    KoTextEditor *editor = m_tool->editor();
    return editor ? KoTextDocument(editor->document()).styleManager() : nullptr;
}

void TableStyleWidget::updateFromTable()
{
    KoTextEditor *editor = m_tool->editor();
    const QTextTable *table = editor ? editor->currentTable() : nullptr;
    KoStyleManager *styleManager = documentStyleManager();
    setEnabled(table && styleManager && !KoTableColumnAndRowStyleManager::isProtected(table));
    if (!table || !styleManager) {
        return;
    }

    m_updating = true;
    const QTextTableFormat format = table->format();
    const int current = format.intProperty(KoTableStyle::TableTemplate);
    // Previews show the parts the table uses, or those a new style turns on.
    QTextTableFormat flags = format;
    if (!current) {
        flags.setProperty(KoTableStyle::UseFirstRowStyles, true);
        flags.setProperty(KoTableStyle::UseBandingRowStyles, true);
    }

    // Document templates first, then the built-in ones the document doesn't have yet.
    const qreal ratio = devicePixelRatioF();
    m_style->clear();
    m_style->addItem(preview(nullptr, styleManager, flags, ratio), i18nc("@item:inlistbox table style", "None"), 0);
    QStringList names;
    for (const KoTextTableTemplate *tableTemplate : styleManager->tableTemplates()) {
        m_style->addItem(preview(tableTemplate, styleManager, flags, ratio), tableTemplate->name(), tableTemplate->styleId());
        names.append(tableTemplate->name());
    }
    const QList<KoTextTableTemplate *> builtIns = m_builtIns->tableTemplates();
    for (int i = 0; i < builtIns.size(); ++i) {
        if (!names.contains(builtIns[i]->name())) {
            m_style->addItem(preview(builtIns[i], m_builtIns, flags, ratio), builtIns[i]->name(), -(i + 1));
        }
    }
    m_style->setCurrentIndex(qMax(0, m_style->findData(current)));

    for (const auto &[property, option] : std::as_const(m_options)) {
        option->setChecked(format.boolProperty(property));
        option->setEnabled(current);
    }
    m_updating = false;
}

void TableStyleWidget::applyStyle(int index)
{
    KoTextEditor *editor = m_tool->editor();
    KoStyleManager *styleManager = documentStyleManager();
    if (!editor || !styleManager) {
        return;
    }
    int templateId = m_style->itemData(index).toInt();
    if (templateId < 0) {
        templateId = importTemplate(m_builtIns->tableTemplates().at(-templateId - 1), m_builtIns, styleManager);
    }
    editor->setTableTemplate(templateId);
    updateFromTable();
    Q_EMIT doneWithFocus();
}

void TableStyleWidget::applyOption(int property, bool enabled)
{
    KoTextEditor *editor = m_tool->editor();
    if (m_updating || !editor || !editor->currentTable()) {
        return;
    }
    QTextTableFormat format = editor->currentTable()->format();
    if (enabled) {
        format.setProperty(property, true);
    } else {
        format.clearProperty(property);
    }
    editor->setTableFormat(format);
    updateFromTable();
    Q_EMIT doneWithFocus();
}
