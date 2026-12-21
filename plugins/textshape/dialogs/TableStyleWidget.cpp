// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableStyleWidget.h"

#include "TableTool.h"

#include <KoParagraphStyle.h>
#include <KoStyleManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableStyle.h>
#include <KoTextDocument.h>
#include <KoTextEditor.h>
#include <KoTextTableTemplate.h>

#include <KLocalizedString>

#include <QApplication>
#include <QCheckBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QListWidget>
#include <QPainter>
#include <QResizeEvent>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTextTable>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
constexpr QSize previewSize(56, 40);
constexpr int previewRows = 4;
constexpr int previewColumns = 5;
constexpr int tilePadding = 5;

struct Edge {
    qreal width = 0;
    QColor color;
};

struct CellLook {
    QColor background;
    Edge top, bottom, left, right;
    QColor text = {};
    bool bold = false;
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
    if (look.text.isValid()) {
        style->paragraphStyle()->setForeground(look.text);
    }
    if (look.bold) {
        style->paragraphStyle()->setFontWeight(QFont::Bold);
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
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {header, strong, strong, side, side, {}, true})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, strong, strong, side, side, {}, true})->styleId());
    tableTemplate->setFirstColumn(cellStyle(manager, name + u" First Column"_s, {band, thin, thin, side, side})->styleId());
    tableTemplate->setLastColumn(cellStyle(manager, name + u" Last Column"_s, {band, thin, thin, side, side})->styleId());
    tableTemplate->setEvenRows(cellStyle(manager, name + u" Band"_s, {band, thin, thin, side, side})->styleId());
    tableTemplate->setEvenColumns(cellStyle(manager, name + u" Column Band"_s, {band, thin, thin, side, side})->styleId());
    manager->add(tableTemplate);
}

void addMinimalTemplate(KoStyleManager *manager)
{
    // Rules above and below the header and at the bottom only.
    const QString name = i18nc("table style", "Minimal");
    const Edge rule{1.5, Qt::black};
    const Edge hairline{0.5, QColor(0xbf, 0xbf, 0xbf)};
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(name);
    tableTemplate->setBody(cellStyle(manager, name + u" Body"_s, {{}, {}, hairline, {}, {}})->styleId());
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {{}, rule, Edge{0.75, Qt::black}, {}, {}, {}, true})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, Edge{0.75, Qt::black}, rule, {}, {}, {}, true})->styleId());
    manager->add(tableTemplate);
}

/// A solid header over light bands, without lines.
void addSolidTemplate(KoStyleManager *manager, const QString &name, const QColor &header, const QColor &headerText, const QColor &band)
{
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(name);
    tableTemplate->setBody(cellStyle(manager, name + u" Body"_s, {})->styleId());
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {header, {}, {}, {}, {}, headerText, true})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, Edge{1.5, header}, {}, {}, {}, {}, true})->styleId());
    tableTemplate->setFirstColumn(cellStyle(manager, name + u" First Column"_s, {band, {}, {}, {}, {}, {}, true})->styleId());
    tableTemplate->setEvenRows(cellStyle(manager, name + u" Band"_s, {band})->styleId());
    tableTemplate->setEvenColumns(cellStyle(manager, name + u" Column Band"_s, {band})->styleId());
    manager->add(tableTemplate);
}

/// A solid header over rows separated by colored lines.
void addLedgerTemplate(KoStyleManager *manager, const QString &name, const QColor &color, const QColor &line)
{
    const Edge rule{0.75, line};
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(name);
    tableTemplate->setBody(cellStyle(manager, name + u" Body"_s, {{}, {}, rule, {}, {}})->styleId());
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {color, {}, {}, {}, {}, Qt::white, true})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, Edge{1.5, color}, Edge{1.5, color}, {}, {}, color, true})->styleId());
    tableTemplate->setFirstColumn(cellStyle(manager, name + u" First Column"_s, {{}, {}, rule, {}, {}, color, true})->styleId());
    manager->add(tableTemplate);
}

/// Colored header text over a strong line, light lines between rows and a bold total.
void addInvoiceTemplate(KoStyleManager *manager)
{
    const QString name = i18nc("table style", "Invoice");
    const QColor accent(0xe0, 0x4e, 0x39);
    const Edge rule{0.75, QColor(0xf3, 0xb7, 0xab)};
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(name);
    tableTemplate->setBody(cellStyle(manager, name + u" Body"_s, {{}, {}, rule, {}, {}})->styleId());
    tableTemplate->setFirstRow(cellStyle(manager, name + u" Header"_s, {{}, {}, Edge{1.5, accent}, {}, {}, accent, true})->styleId());
    tableTemplate->setLastRow(cellStyle(manager, name + u" Total"_s, {{}, Edge{1.5, accent}, {}, {}, {}, {}, true})->styleId());
    manager->add(tableTemplate);
}

/// The built-in templates, in the order they are offered.
QList<KoTextTableTemplate *> addBuiltInTemplates(KoStyleManager *manager)
{
    addBandedTemplate(manager, i18nc("table style", "Grid"), QColor(0xe6, 0xe6, 0xe6), QColor(0xf5, 0xf5, 0xf5), Qt::black, true);
    addMinimalTemplate(manager);
    addBandedTemplate(manager, i18nc("table style", "Blue"), QColor(0xb4, 0xc7, 0xe7), QColor(0xda, 0xe3, 0xf3), QColor(0x2f, 0x55, 0x97), false);
    addBandedTemplate(manager, i18nc("table style", "Green"), QColor(0xc5, 0xe0, 0xb3), QColor(0xe2, 0xef, 0xd9), QColor(0x53, 0x81, 0x35), false);
    addBandedTemplate(manager, i18nc("table style", "Orange"), QColor(0xf7, 0xca, 0xac), QColor(0xfb, 0xe4, 0xd5), QColor(0xc5, 0x5a, 0x11), false);
    addBandedTemplate(manager, i18nc("table style", "Gray"), QColor(0xd9, 0xd9, 0xd9), QColor(0xf2, 0xf2, 0xf2), QColor(0x80, 0x80, 0x80), true);
    addSolidTemplate(manager, i18nc("table style", "Navy"), QColor(0x1f, 0x38, 0x64), Qt::white, QColor(0xdc, 0xe6, 0xf2));
    addSolidTemplate(manager, i18nc("table style", "Olive"), QColor(0x5e, 0x6b, 0x4e), Qt::white, QColor(0xe3, 0xe7, 0xdc));
    addSolidTemplate(manager, i18nc("table style", "Yellow"), QColor(0xf2, 0xb7, 0x05), QColor(0x1a, 0x1a, 0x1a), QColor(0xf2, 0xf2, 0xf2));
    addLedgerTemplate(manager, i18nc("table style", "Ledger"), QColor(0x1f, 0x3f, 0xa0), QColor(0x9d, 0xb0, 0xe0));
    addLedgerTemplate(manager, i18nc("table style", "Rose"), QColor(0xd6, 0x33, 0x6c), QColor(0xf0, 0xa8, 0xc0));
    addInvoiceTemplate(manager);
    // Ids grow in creation order.
    QList<KoTextTableTemplate *> templates = manager->tableTemplates();
    std::sort(templates.begin(), templates.end(), [](const KoTextTableTemplate *a, const KoTextTableTemplate *b) {
        return a->styleId() < b->styleId();
    });
    return templates;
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
            const auto drawText = [&painter, &rect](const QColor &color, bool bold) {
                const qreal height = bold ? 2 : 1;
                painter.fillRect(QRectF(rect.left() + 2, rect.center().y() - height / 2, rect.width() * 0.55, height), color);
            };
            const QColor textColor(0x80, 0x80, 0x80);
            if (!style) {
                // No template: the plain grid of a new table.
                painter.setPen(QPen(Qt::black, 1));
                painter.drawRect(rect);
                drawText(textColor, false);
                continue;
            }
            painter.fillRect(rect, style->background());
            const KoParagraphStyle *text = style->paragraphStyle();
            drawText(text->hasProperty(QTextFormat::ForegroundBrush) ? text->foreground().color() : textColor, text->fontWeight() >= QFont::Bold);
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

namespace
{
/// Style tiles that fill the width and grow in height so every style shows without scrolling.
class StyleGrid : public QListWidget
{
public:
    explicit StyleGrid(QWidget *parent)
        : QListWidget(parent)
    {
        setViewMode(QListView::IconMode);
        setMovement(QListView::Static);
        setResizeMode(QListView::Adjust);
        setWrapping(true);
        setIconSize(previewSize);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setItemDelegate(new TileDelegate(this));
        QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
        setGridSize(tileSize(3 * minimumTileWidth() + 1));
    }

    bool hasHeightForWidth() const override
    {
        return true;
    }

    int heightForWidth(int width) const override
    {
        const int frame = 2 * frameWidth();
        const int columns = columnCount(width - frame);
        const int rows = (count() + columns - 1) / columns;
        return rows * tileHeight() + frame;
    }

    QSize sizeHint() const override
    {
        const int width = 3 * minimumTileWidth() + 1 + 2 * frameWidth();
        return QSize(width, heightForWidth(width));
    }

    QSize minimumSizeHint() const override
    {
        return QSize(minimumTileWidth() + 1 + 2 * frameWidth(), tileHeight() + 2 * frameWidth());
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        // Share the width out between the columns so there is no gap on the right.
        const QSize size = tileSize(viewport()->width());
        if (gridSize() != size) {
            setGridSize(size);
        }
        QListWidget::resizeEvent(event);
        if (height() != heightForWidth(width())) {
            updateGeometry();
        }
    }

private:
    class TileDelegate : public QStyledItemDelegate
    {
    public:
        explicit TileDelegate(QListView *view)
            : QStyledItemDelegate(view)
            , m_view(view)
        {
        }

        QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
        {
            return m_view->gridSize();
        }

        void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            QStyleOptionViewItem tile(option);
            initStyleOption(&tile, index);
            QStyle *style = tile.widget ? tile.widget->style() : QApplication::style();
            style->drawPrimitive(QStyle::PE_PanelItemViewItem, &tile, painter, tile.widget);

            const QRect content = tile.rect.adjusted(tilePadding, tilePadding, -tilePadding, -tilePadding);
            const QRect iconRect(QPoint(content.center().x() - previewSize.width() / 2, content.top()), previewSize);
            tile.icon.paint(painter, iconRect);

            const QRect textRect(content.left(), iconRect.bottom() + 1 + tilePadding, content.width(), tile.fontMetrics.height());
            const QPalette::ColorGroup group = !(tile.state & QStyle::State_Enabled) ? QPalette::Disabled
                : (tile.state & QStyle::State_Active)                                ? QPalette::Active
                                                                                     : QPalette::Inactive;
            const auto role = tile.state & QStyle::State_Selected ? QPalette::HighlightedText : QPalette::Text;
            painter->save();
            painter->setPen(tile.palette.color(group, role));
            painter->setFont(tile.font);
            painter->drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, tile.fontMetrics.elidedText(tile.text, Qt::ElideRight, textRect.width()));
            painter->restore();
        }

    private:
        QListView *const m_view;
    };

    int minimumTileWidth() const
    {
        return previewSize.width() + 16;
    }

    int tileHeight() const
    {
        return previewSize.height() + fontMetrics().height() + 3 * tilePadding;
    }

    // QListView wraps a row that fills the width exactly, so keep a pixel spare.
    int columnCount(int viewportWidth) const
    {
        return qMax(1, (viewportWidth - 1) / minimumTileWidth());
    }

    QSize tileSize(int viewportWidth) const
    {
        return QSize(qMax(minimumTileWidth(), (viewportWidth - 1) / columnCount(viewportWidth)), tileHeight());
    }
};
}

TableStyleWidget::TableStyleWidget(TableTool *tool, QWidget *parent)
    : QWidget(parent)
    , m_tool(tool)
    , m_builtIns(new KoStyleManager(this))
    , m_style(new StyleGrid(this))
{
    m_builtInOrder = addBuiltInTemplates(m_builtIns);

    auto *layout = new QFormLayout(this);
    layout->setContentsMargins({});
    m_style->setAccessibleName(i18nc("@label", "Table style"));
    layout->addRow(m_style);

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

    connect(m_style, &QListWidget::itemClicked, this, &TableStyleWidget::applyStyle);
    connect(m_style, &QListWidget::itemActivated, this, &TableStyleWidget::applyStyle);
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

    // A stable order: None, the built-in styles, then other templates of the document. A built-in
    // style the document already has is shown with the document's copy.
    const qreal ratio = devicePixelRatioF();
    m_style->clear();
    const auto addStyle = [this](const QIcon &icon, const QString &name, int id) {
        auto *item = new QListWidgetItem(icon, name, m_style);
        item->setData(Qt::UserRole, id);
        item->setToolTip(name);
    };
    addStyle(preview(nullptr, styleManager, flags, ratio), i18nc("@item:inlistbox table style", "None"), 0);
    QList<KoTextTableTemplate *> documentTemplates = styleManager->tableTemplates();
    for (int i = 0; i < m_builtInOrder.size(); ++i) {
        const KoTextTableTemplate *builtIn = m_builtInOrder[i];
        if (KoTextTableTemplate *copy = styleManager->tableTemplate(builtIn->name())) {
            documentTemplates.removeOne(copy);
            addStyle(preview(copy, styleManager, flags, ratio), copy->name(), copy->styleId());
        } else {
            addStyle(preview(builtIn, m_builtIns, flags, ratio), builtIn->name(), -(i + 1));
        }
    }
    for (const KoTextTableTemplate *tableTemplate : std::as_const(documentTemplates)) {
        addStyle(preview(tableTemplate, styleManager, flags, ratio), tableTemplate->name(), tableTemplate->styleId());
    }
    for (int row = 0; row < m_style->count(); ++row) {
        if (m_style->item(row)->data(Qt::UserRole).toInt() == current) {
            m_style->setCurrentRow(row);
        }
    }
    m_style->updateGeometry();

    for (const auto &[property, option] : std::as_const(m_options)) {
        option->setChecked(format.boolProperty(property));
        option->setEnabled(current);
    }
    m_updating = false;
}

void TableStyleWidget::applyStyle(QListWidgetItem *item)
{
    KoTextEditor *editor = m_tool->editor();
    KoStyleManager *styleManager = documentStyleManager();
    if (!editor || !styleManager) {
        return;
    }
    int templateId = item->data(Qt::UserRole).toInt();
    if (templateId < 0) {
        templateId = importTemplate(m_builtInOrder.at(-templateId - 1), m_builtIns, styleManager);
    }
    editor->setTableTemplate(templateId);
    // Rebuilding the grid now would delete the clicked item while it emits.
    QTimer::singleShot(0, this, &TableStyleWidget::updateFromTable);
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
