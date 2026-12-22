// SPDX-FileCopyrightText: 2011 Jignesh Kakadiya <jigneshhk1992@gmail.com>
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "SimpleSetupWidget.h"

#include "KWDocument.h"
#include "KWView.h"
#include "commands/KWChangePageStyleCommand.h"
#include "commands/KWNewPageStyleCommand.h"
#include "frames/KWFrameLayout.h"
#include "frames/KWTextFrameSet.h"
#include "ui_SimpleSetupWidget.h"

#include <KLocalizedString>
#include <KoAspectButton.h>
#include <KoColorBackground.h>
#include <KoColumns.h>
#include <KoFillConfigWidget.h>
#include <KoGradientBackground.h>
#include <KoPagePreviewWidget.h>
#include <KoPatternBackground.h>
#include <KoTextDocument.h>
#include <KoTextEditor.h>
#include <KoUnit.h>
#include <KoUnitDoubleSpinBox.h>
#include <kundo2command.h>

#include <QAction>
#include <QComboBox>
#include <QFormLayout>
#include <QGradient>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLineF>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
QSharedPointer<KoGradientBackground> compatiblePageGradient(const KoGradientBackground &background)
{
    const auto *gradient = background.gradient();
    const auto transform = background.transform();
    QGradientStops stops = gradient->stops();
    for (auto &stop : stops) {
        const auto color = stop.second.toRgb();
        // Page gradient presets are composited onto white paper.
        const qreal alpha = color.alphaF();
        stop.second = QColor::fromRgbF(1 - alpha * (1 - color.redF()), 1 - alpha * (1 - color.greenF()), 1 - alpha * (1 - color.blueF()));
    }
    const auto create = [&stops](QGradient &pageGradient) {
        pageGradient.setStops(stops);
        pageGradient.setCoordinateMode(QGradient::ObjectBoundingMode);
        return QSharedPointer<KoGradientBackground>::create(pageGradient);
    };

    const qreal radius = std::sqrt(0.5);
    if (gradient->type() == QGradient::RadialGradient) {
        const auto *radial = static_cast<const QRadialGradient *>(gradient);
        const QPointF mapped = transform.map(radial->center());
        const QPointF center(qBound(0, qRound(mapped.x() * 100), 100) / 100.0, qBound(0, qRound(mapped.y() * 100), 100) / 100.0);
        QRadialGradient pageGradient(center, radius);
        return create(pageGradient);
    }

    qreal angle = 315;
    if (gradient->type() == QGradient::LinearGradient) {
        const auto *linear = static_cast<const QLinearGradient *>(gradient);
        const QLineF direction(transform.map(linear->start()), transform.map(linear->finalStop()));
        angle = qRound(direction.angle() * 10) / 10.0;
    }
    const QPointF center(0.5, 0.5);
    const QPointF endpointOffset = QLineF::fromPolar(radius, angle).p2();
    QLinearGradient pageGradient(center - endpointOffset, center + endpointOffset);
    return create(pageGradient);
}

std::array<qreal *, 4> marginFields(KoPageLayout &layout)
{
    return {layout.leftMargin < 0 ? &layout.bindingSide : &layout.leftMargin,
            layout.rightMargin < 0 ? &layout.pageEdge : &layout.rightMargin,
            &layout.topMargin,
            &layout.bottomMargin};
}

QSizeF minimumPageSize(KoPageLayout layout, const KoColumns &columns)
{
    const auto margins = marginFields(layout);
    qreal textWidth = 10;
    if (columns.columnData.isEmpty()) {
        textWidth = 10 * columns.count + columns.gapWidth * (columns.count - 1);
    } else {
        const qreal total = columns.totalRelativeWidth();
        for (const auto &column : columns.columnData) {
            if (column.relativeWidth > 0) {
                textWidth = qMax(textWidth, (10 + column.leftMargin + column.rightMargin) * total / column.relativeWidth);
            }
        }
    }
    return QSizeF(textWidth + *margins[0] + *margins[1] + layout.leftPadding + layout.rightPadding,
                  10 + *margins[2] + *margins[3] + layout.topPadding + layout.bottomPadding);
}

class PageLayoutCommand : public KUndo2Command
{
public:
    PageLayoutCommand(KWDocument *document, const KWPageStyle &style, const KoPageLayout &layout, const KoColumns &columns, KoText::Direction direction)
        : KUndo2Command(kundo2_i18nc("Undo command for editing page geometry or columns", "Change Page Layout"))
        , m_document(document)
        , m_style(style)
        , m_before(style.pageLayout())
        , m_after(layout)
        , m_columnsBefore(style.columns())
        , m_columnsAfter(columns)
        , m_directionBefore(style.direction())
        , m_directionAfter(direction)
    {
    }

    void redo() override
    {
        apply(m_after, m_columnsAfter, m_directionAfter);
    }

    void undo() override
    {
        apply(m_before, m_columnsBefore, m_directionBefore);
    }

private:
    void apply(const KoPageLayout &layout, const KoColumns &columns, KoText::Direction direction)
    {
        m_style.setPageLayout(layout);
        m_style.setColumns(columns);
        m_style.setDirection(direction);
        m_document->updatePagesForStyle(m_style);
    }

    KWDocument *m_document;
    KWPageStyle m_style;
    KoPageLayout m_before;
    KoPageLayout m_after;
    KoColumns m_columnsBefore;
    KoColumns m_columnsAfter;
    KoText::Direction m_directionBefore;
    KoText::Direction m_directionAfter;
};

class RemovePageStyleCommand : public KUndo2Command
{
public:
    RemovePageStyleCommand(KWDocument *document, const KWPageStyle &style)
        : KUndo2Command(kundo2_i18nc("Undo command for deleting an unused page style", "Delete Page Style"))
        , m_document(document)
        , m_style(style)
    {
    }

    void redo() override
    {
        m_document->pageManager()->removePageStyle(m_style);
        m_document->firePageSetupChanged();
    }

    void undo() override
    {
        m_document->pageManager()->addPageStyle(m_style);
        m_document->firePageSetupChanged();
    }

private:
    KWDocument *m_document;
    KWPageStyle m_style;
};

class PageBackgroundCommand : public KUndo2Command
{
public:
    PageBackgroundCommand(KWDocument *document, const KWPageStyle &style, const QSharedPointer<KoShapeBackground> &background)
        : KUndo2Command(kundo2_i18nc("Undo command for editing the page fill", "Change Page Background"))
        , m_document(document)
        , m_style(style)
        , m_before(style.background())
        , m_after(background)
    {
    }

    void redo() override
    {
        apply(m_after);
    }

    void undo() override
    {
        apply(m_before);
    }

private:
    void apply(const QSharedPointer<KoShapeBackground> &background)
    {
        m_style.setBackground(background);
        const auto pages = m_document->pageManager()->pages(m_style.name());
        for (const auto &page : pages)
            m_document->frameLayout()->createNewFramesForPage(page.pageNumber());
        m_document->firePageSetupChanged();
    }

    KWDocument *m_document;
    KWPageStyle m_style;
    QSharedPointer<KoShapeBackground> m_before;
    QSharedPointer<KoShapeBackground> m_after;
};
}

SimpleSetupWidget::SimpleSetupWidget(KWView *view, QWidget *parent)
    : QWidget(parent)
    , m_view(view)
    , m_pageLayoutAction(view->action("format_page"))
    , m_fill(new KoFillConfigWidget(this, KoFillConfigWidget::Target::Background))
    , m_leadingMarginLabel(new QLabel(this))
    , m_trailingMarginLabel(new QLabel(this))
    , m_margins{new KoUnitDoubleSpinBox(this), new KoUnitDoubleSpinBox(this), new KoUnitDoubleSpinBox(this), new KoUnitDoubleSpinBox(this)}
    , m_columns(new QSpinBox(this))
    , m_columnGap(new KoUnitDoubleSpinBox(this))
    , m_style(new QComboBox(this))
    , m_applyStyle(new QPushButton(i18nc("@action:button", "Apply Style"), this))
    , m_styleName(new QLineEdit(this))
    , m_cloneStyle(new QPushButton(i18nc("@action:button", "Clone"), this))
    , m_removeStyle(new QPushButton(i18nc("@action:button", "Delete"), this))
{
    Ui::SimpleSetupWidget paper;
    paper.setupUi(this);
    m_sections.append(this);
    m_preview = paper.pageLayoutPreview;
    m_width = paper.widthSpinBox;
    m_height = paper.heightSpinBox;
    m_aspect = paper.aspectButton;
    m_paperSize = paper.pagePaperSize;
    m_orientation = paper.pageOrientation;
    m_unit = paper.pageUnit;
    m_direction = paper.pageTextDirection;

    m_aspect->setKeepAspectRatio(false);
    m_aspect->setToolTip(m_aspect->accessibleName());
    for (auto *field : {m_width, m_height}) {
        connect(field, &QAbstractSpinBox::editingFinished, this, [this, field] {
            resizePage(field);
        });
    }

    m_paperSize->addItems(KoPageFormat::localizedPageFormatNames());
    m_orientation->addItem(i18nc("@item:inlistbox Page orientation", "Portrait"), KoPageFormat::Portrait);
    m_orientation->addItem(i18nc("@item:inlistbox Page orientation", "Landscape"), KoPageFormat::Landscape);
    m_unit->addItems(KoUnit::listOfUnitNameForUi(KoUnit::HidePixel));
    m_direction->addItem(i18nc("@item:inlistbox Text direction", "Automatic"), KoText::AutoDirection);
    m_direction->addItem(i18nc("@item:inlistbox Text direction", "Left to right"), KoText::LeftRightTopBottom);
    m_direction->addItem(i18nc("@item:inlistbox Text direction", "Right to left"), KoText::RightLeftTopBottom);
    connect(m_paperSize, &QComboBox::activated, this, &SimpleSetupWidget::changePaper);
    connect(m_orientation, &QComboBox::activated, this, &SimpleSetupWidget::changePaper);
    connect(m_unit, &QComboBox::activated, this, [this](int index) {
        m_view->kwdocument()->setUnit(KoUnit::fromListForUi(index, KoUnit::HidePixel));
    });
    connect(m_direction, &QComboBox::activated, this, &SimpleSetupWidget::changeDirection);

    const auto addSection = [this](const QString &title) {
        auto *section = new QWidget(this);
        section->setWindowTitle(title);
        m_sections.append(section);
        auto *form = new QFormLayout(section);
        form->setContentsMargins({});
        form->setHorizontalSpacing(10);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        return form;
    };

    auto *fillForm = addSection(i18nc("@title:group", "Fill"));
    m_fill->setObjectName(QStringLiteral("pageBackgroundFill"));
    fillForm->addRow(m_fill);
    connect(m_fill, &KoFillConfigWidget::backgroundChanged, this, &SimpleSetupWidget::changeBackground);

    auto *marginForm = addSection(i18nc("@title:group", "Margins"));
    m_margins[0]->setObjectName(QStringLiteral("pageLeadingMargin"));
    auto *marginGrid = new QGridLayout;
    marginGrid->setHorizontalSpacing(10);
    marginGrid->setVerticalSpacing(4);
    marginGrid->setColumnStretch(0, 1);
    marginGrid->setColumnStretch(1, 1);
    auto *topLabel = new QLabel(i18nc("@label:spinbox", "Top"), this);
    auto *bottomLabel = new QLabel(i18nc("@label:spinbox", "Bottom"), this);
    const std::array labels{m_leadingMarginLabel, m_trailingMarginLabel, topLabel, bottomLabel};
    for (std::size_t index = 0; index < m_margins.size(); ++index) {
        const int row = index < 2 ? 2 : 0;
        const int column = index % 2;
        labels[index]->setBuddy(m_margins[index]);
        marginGrid->addWidget(labels[index], row, column);
        marginGrid->addWidget(m_margins[index], row + 1, column);
        m_margins[index]->setKeyboardTracking(false);
        connect(m_margins[index], &QAbstractSpinBox::editingFinished, this, [this, index] {
            changeMargin(index);
        });
    }
    marginForm->addRow(marginGrid);
    auto *columnsForm = addSection(i18nc("@title:group", "Columns"));
    m_columns->setObjectName(QStringLiteral("pageColumns"));
    m_columns->setRange(1, 99);
    m_columns->setKeyboardTracking(false);
    m_columnGap->setObjectName(QStringLiteral("pageColumnGap"));
    m_columnGap->setKeyboardTracking(false);
    auto *columnFields = new QGridLayout;
    columnFields->setHorizontalSpacing(10);
    columnFields->setVerticalSpacing(4);
    columnFields->setColumnStretch(0, 1);
    columnFields->setColumnStretch(1, 1);
    auto *columnCountLabel = new QLabel(i18nc("@label:spinbox", "Columns"), this);
    auto *columnGapLabel = new QLabel(i18nc("@label:spinbox", "Spacing"), this);
    columnCountLabel->setBuddy(m_columns);
    columnGapLabel->setBuddy(m_columnGap);
    columnFields->addWidget(columnCountLabel, 0, 0);
    columnFields->addWidget(columnGapLabel, 0, 1);
    columnFields->addWidget(m_columns, 1, 0);
    columnFields->addWidget(m_columnGap, 1, 1);
    columnsForm->addRow(columnFields);
    connect(m_columns, &QAbstractSpinBox::editingFinished, this, &SimpleSetupWidget::changeColumns);
    connect(m_columnGap, &QAbstractSpinBox::editingFinished, this, &SimpleSetupWidget::changeColumns);
    auto *styleForm = addSection(i18nc("@title:group", "Page Style"));
    m_style->setObjectName(QStringLiteral("pageStyle"));
    m_style->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    styleForm->addRow(i18nc("@label:listbox", "Style"), m_style);
    auto *styleActions = new QHBoxLayout;
    styleActions->addWidget(m_applyStyle);
    styleActions->addWidget(m_removeStyle);
    styleForm->addRow(styleActions);
    m_styleName->setPlaceholderText(i18nc("@info:placeholder", "New style name"));
    m_styleName->setAccessibleName(i18nc("@label:textbox", "New style name"));
    auto *cloneRow = new QHBoxLayout;
    cloneRow->addWidget(m_styleName, 1);
    cloneRow->addWidget(m_cloneStyle);
    styleForm->addRow(cloneRow);
    m_applyStyle->setObjectName(QStringLiteral("applyPageStyle"));
    m_cloneStyle->setObjectName(QStringLiteral("clonePageStyle"));
    m_removeStyle->setObjectName(QStringLiteral("deletePageStyle"));
    m_styleName->setObjectName(QStringLiteral("newPageStyleName"));
    connect(m_style, &QComboBox::currentIndexChanged, this, &SimpleSetupWidget::updateStyleActions);
    connect(m_styleName, &QLineEdit::textChanged, this, &SimpleSetupWidget::updateStyleActions);
    connect(m_applyStyle, &QPushButton::clicked, this, &SimpleSetupWidget::applyStyle);
    connect(m_cloneStyle, &QPushButton::clicked, this, &SimpleSetupWidget::cloneStyle);
    connect(m_removeStyle, &QPushButton::clicked, this, &SimpleSetupWidget::removeStyle);
    connect(m_pageLayoutAction, &QAction::changed, this, &SimpleSetupWidget::updatePage);

    connect(view->kwdocument(), &KWDocument::pageSetupChanged, this, &SimpleSetupWidget::updatePage);
    connect(view->kwdocument(), &KoDocument::unitChanged, this, &SimpleSetupWidget::updatePage);
    connect(view, &KWView::currentPageChanged, this, &SimpleSetupWidget::updatePage);
    updatePage();
}

SimpleSetupWidget::~SimpleSetupWidget() = default;

QList<QPointer<QWidget>> SimpleSetupWidget::sections() const
{
    return m_sections;
}

void SimpleSetupWidget::updatePage()
{
    const KWPage page = m_view->currentPage();
    for (const auto &section : m_sections) {
        if (section)
            section->setEnabled(page.isValid());
    }
    if (!page.isValid()) {
        return;
    }

    const KoUnit unit = m_view->kwdocument()->unit();
    const KWPageStyle style = page.pageStyle();
    auto layout = style.pageLayout();
    const bool editable = m_view->kwdocument()->isReadWrite();
    const bool editableSize = editable && layout.format == KoPageFormat::CustomSize;
    m_width->setUnit(unit);
    m_height->setUnit(unit);
    m_width->setReadOnly(!editableSize);
    m_height->setReadOnly(!editableSize);
    m_aspect->setEnabled(editableSize);
    m_width->setMinMaxStep(1, qMax(10000.0, page.width()), 1);
    m_height->setMinMaxStep(1, qMax(10000.0, page.height()), 1);
    m_width->changeValue(page.width());
    m_height->changeValue(page.height());
    m_displayedSize = QSizeF(m_width->value(), m_height->value());

    m_paperSize->setCurrentIndex(layout.format);
    m_orientation->setCurrentIndex(m_orientation->findData(layout.orientation));
    m_unit->setCurrentIndex(unit.indexInListForUi(KoUnit::HidePixel));
    m_direction->setCurrentIndex(qMax(0, m_direction->findData(style.direction())));
    m_paperSize->setEnabled(editable);
    m_orientation->setEnabled(editable);
    m_direction->setEnabled(editable);
    m_leadingMarginLabel->setText(style.isPageSpread() ? i18nc("@label:spinbox", "Inner") : i18nc("@label:spinbox", "Left"));
    m_trailingMarginLabel->setText(style.isPageSpread() ? i18nc("@label:spinbox", "Outer") : i18nc("@label:spinbox", "Right"));
    const auto margins = marginFields(layout);
    const auto columns = style.columns();
    const auto minimum = minimumPageSize(layout, columns);
    for (std::size_t index = 0; index < m_margins.size(); ++index) {
        auto *field = m_margins[index];
        const qreal remaining = index < 2 ? layout.width - minimum.width() : layout.height - minimum.height();
        const qreal value = qMax(0.0, *margins[index]);
        field->setUnit(unit);
        field->setMinMaxStep(0, value + qMax(0.0, remaining), 1);
        field->changeValue(value);
        field->setReadOnly(!editable);
        m_displayedMargins[index] = field->value();
    }
    m_columns->setMaximum(qMax(99, columns.count));
    m_columns->setValue(columns.count);
    m_columns->setReadOnly(!editable);
    m_columnGap->setUnit(unit);
    const qreal additionalGap = columns.count > 1 ? qMax(0.0, layout.width - minimum.width()) / (columns.count - 1) : 0;
    m_columnGap->setMinMaxStep(0, columns.gapWidth + additionalGap, 1);
    m_columnGap->changeValue(columns.gapWidth);
    m_displayedColumnGap = m_columnGap->value();
    m_columnGap->setEnabled(columns.count > 1 && columns.columnData.isEmpty());
    m_columnGap->setReadOnly(!editable);
    if (style.isPageSpread())
        layout.width *= 2;
    m_preview->setPageLayout(layout);
    m_preview->setColumns(columns);
    m_preview->setBackground(style.background());
    m_fill->setBackground(style.background());
    m_fill->setEnabled(editable);

    const QString selectedStyle = m_activeStyleName == style.name() ? m_style->currentData().toString() : style.name();
    m_activeStyleName = style.name();
    {
        const QSignalBlocker blocker(m_style);
        const auto styles = m_view->kwdocument()->pageManager()->pageStyles();
        auto names = styles.keys();
        std::sort(names.begin(), names.end());
        m_style->clear();
        for (const auto &name : names) {
            const auto pageStyle = styles.value(name);
            const auto displayName = pageStyle.displayName();
            m_style->addItem(displayName.isEmpty() ? name : displayName, name);
        }
        const int index = m_style->findData(selectedStyle);
        m_style->setCurrentIndex(index >= 0 ? index : m_style->findData(style.name()));
    }
    updateStyleActions();
}

void SimpleSetupWidget::resizePage(KoUnitDoubleSpinBox *field)
{
    const auto page = m_view->currentPage();
    if (field->isReadOnly() || !page.isValid() || !m_view->kwdocument()->isReadWrite())
        return;

    const bool widthChanged = field == m_width;
    const qreal value = field->value();
    if (value == (widthChanged ? m_displayedSize.width() : m_displayedSize.height()))
        return;

    const auto style = page.pageStyle();
    auto layout = style.pageLayout();
    const auto minimum = minimumPageSize(layout, style.columns());
    const qreal minWidth = qMin(layout.width, minimum.width());
    const qreal minHeight = qMin(layout.height, minimum.height());
    if (m_aspect->keepAspectRatio() && layout.width > 0 && layout.height > 0) {
        const qreal scale = qMax(value / (widthChanged ? layout.width : layout.height), qMax(minWidth / layout.width, minHeight / layout.height));
        layout.width *= scale;
        layout.height *= scale;
    } else if (widthChanged) {
        layout.width = qMax(value, minWidth);
    } else {
        layout.height = qMax(value, minHeight);
    }

    if (layout.width == page.width() && layout.height == page.height()) {
        updatePage();
        return;
    }
    layout.orientation = layout.width > layout.height ? KoPageFormat::Landscape : KoPageFormat::Portrait;
    applyLayout(layout, style.columns(), style.direction());
}

void SimpleSetupWidget::changePaper()
{
    const auto page = m_view->currentPage();
    if (!page.isValid())
        return;

    const auto style = page.pageStyle();
    auto layout = style.pageLayout();
    const auto format = static_cast<KoPageFormat::Format>(m_paperSize->currentIndex());
    const auto orientation = static_cast<KoPageFormat::Orientation>(m_orientation->currentData().toInt());
    if (format == layout.format && orientation == layout.orientation)
        return;

    if (format != KoPageFormat::CustomSize) {
        layout.width = MM_TO_POINT(KoPageFormat::width(format, orientation));
        layout.height = MM_TO_POINT(KoPageFormat::height(format, orientation));
    } else if (orientation != layout.orientation) {
        std::swap(layout.width, layout.height);
    }
    layout.format = format;
    layout.orientation = orientation;
    applyLayout(layout, style.columns(), style.direction());
}

void SimpleSetupWidget::changeMargin(std::size_t index)
{
    const auto page = m_view->currentPage();
    const auto *field = m_margins[index];
    if (!page.isValid() || field->isReadOnly() || field->value() == m_displayedMargins[index])
        return;

    const auto style = page.pageStyle();
    const auto columns = style.columns();
    auto layout = style.pageLayout();
    const auto minimum = minimumPageSize(layout, columns);
    auto &margin = *marginFields(layout)[index];
    const qreal remaining = index < 2 ? layout.width - minimum.width() : layout.height - minimum.height();
    margin = qMin(field->value(), qMax(0.0, margin) + qMax(0.0, remaining));
    applyLayout(layout, columns, style.direction());
}

void SimpleSetupWidget::changeColumns()
{
    const auto page = m_view->currentPage();
    if (!page.isValid() || m_columns->isReadOnly())
        return;

    const auto style = page.pageStyle();
    const auto layout = style.pageLayout();
    auto columns = style.columns();
    if (m_columns->value() != columns.count) {
        columns.count = m_columns->value();
        columns.columnData.clear();
    } else if (m_columnGap->isEnabled() && m_columnGap->value() != m_displayedColumnGap) {
        columns.gapWidth = m_columnGap->value();
    } else {
        return;
    }
    if (columns.count > 1) {
        const qreal excess = minimumPageSize(layout, columns).width() - layout.width;
        if (excess > 0) {
            columns.gapWidth = qMax(0.0, columns.gapWidth - excess / (columns.count - 1));
        }
    }
    applyLayout(layout, columns, style.direction());
}

void SimpleSetupWidget::changeDirection()
{
    const auto page = m_view->currentPage();
    if (!page.isValid())
        return;

    const auto style = page.pageStyle();
    applyLayout(style.pageLayout(), style.columns(), static_cast<KoText::Direction>(m_direction->currentData().toInt()));
}

void SimpleSetupWidget::changeBackground(const QSharedPointer<KoShapeBackground> &background)
{
    auto *document = m_view->kwdocument();
    const auto page = m_view->currentPage();
    if (!page.isValid() || !document->isReadWrite())
        return;

    const auto style = page.pageStyle();
    const auto previous = style.background();
    if (previous == background)
        return;

    const auto color = qSharedPointerDynamicCast<KoColorBackground>(background);
    const auto previousColor = qSharedPointerDynamicCast<KoColorBackground>(previous);
    if (color && previousColor && previousColor->color() == color->color() && previousColor->style() == color->style())
        return;

    if (const auto gradient = qSharedPointerDynamicCast<KoGradientBackground>(background)) {
        document->addCommand(new PageBackgroundCommand(document, style, compatiblePageGradient(*gradient)));
    } else if (const auto pattern = qSharedPointerDynamicCast<KoPatternBackground>(background)) {
        const auto fill = QSharedPointer<KoPatternBackground>::create(document->resourceManager()->imageCollection());
        fill->setPattern(pattern->pattern());
        document->addCommand(new PageBackgroundCommand(document, style, fill));
    } else {
        document->addCommand(new PageBackgroundCommand(document, style, background));
    }
}

void SimpleSetupWidget::updateStyleActions()
{
    const auto *document = m_view->kwdocument();
    const auto *manager = document->pageManager();
    const auto name = m_style->currentData().toString();
    const bool editable = document->isReadWrite() && !name.isEmpty();
    const auto newName = m_styleName->text().trimmed();
    m_applyStyle->setEnabled(editable && name != m_activeStyleName);
    m_styleName->setEnabled(editable);
    m_cloneStyle->setEnabled(editable && !newName.isEmpty() && !manager->pageStyle(newName).isValid());
    const auto styles = manager->pageStyles();
    const bool referenced = std::any_of(styles.begin(), styles.end(), [&name](const KWPageStyle &style) {
        return style.name() != name && style.nextStyleName() == name;
    });
    m_removeStyle->setEnabled(editable && name != manager->defaultPageStyle().name() && manager->pages(name).isEmpty() && !referenced);
    m_removeStyle->setToolTip(i18nc("@info:tooltip", "Delete an unused page style"));
}

void SimpleSetupWidget::applyStyle()
{
    auto page = m_view->currentPage();
    auto *document = m_view->kwdocument();
    const auto style = document->pageManager()->pageStyle(m_style->currentData().toString());
    if (m_applyStyle->isEnabled() && page.isValid() && style.isValid() && style != page.pageStyle()) {
        auto command = std::make_unique<KWChangePageStyleCommand>(document, page, style);
        if (auto *frames = document->mainFrameSet()) {
            KoTextDocument(frames->document()).textEditor()->addCommand(std::move(command));
        } else {
            document->addCommand(std::move(command));
        }
    }
}

void SimpleSetupWidget::cloneStyle()
{
    if (!m_cloneStyle->isEnabled())
        return;

    auto *document = m_view->kwdocument();
    const auto name = m_styleName->text().trimmed();
    auto style = document->pageManager()->pageStyle(m_style->currentData().toString());
    if (!style.isValid() || name.isEmpty() || document->pageManager()->pageStyle(name).isValid())
        return;

    style.detach(name);
    document->addCommand(new KWNewPageStyleCommand(document, style));
    m_styleName->clear();
    m_style->setCurrentIndex(m_style->findData(name));
}

void SimpleSetupWidget::removeStyle()
{
    updateStyleActions();
    if (!m_removeStyle->isEnabled())
        return;

    auto *document = m_view->kwdocument();
    const auto style = document->pageManager()->pageStyle(m_style->currentData().toString());
    document->addCommand(new RemovePageStyleCommand(document, style));
}

void SimpleSetupWidget::applyLayout(const KoPageLayout &layout, const KoColumns &columns, KoText::Direction direction)
{
    auto *document = m_view->kwdocument();
    const auto page = m_view->currentPage();
    if (!page.isValid() || !document->isReadWrite())
        return;

    const auto style = page.pageStyle();
    const auto previous = style.pageLayout();
    const auto previousColumns = style.columns();
    const auto minimum = minimumPageSize(layout, columns);
    const auto previousMinimum = minimumPageSize(previous, previousColumns);
    if (minimum.width() - layout.width > qMax(0.0, previousMinimum.width() - previous.width) + 0.0001
        || minimum.height() - layout.height > qMax(0.0, previousMinimum.height() - previous.height) + 0.0001
        || (layout == previous && layout.format == previous.format && layout.orientation == previous.orientation && columns == previousColumns
            && direction == style.direction())) {
        updatePage();
        return;
    }
    document->addCommand(new PageLayoutCommand(document, style, layout, columns, direction));
}
