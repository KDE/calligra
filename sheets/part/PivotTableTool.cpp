// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "PivotTableTool.h"

#include "CellTool.h"
#include "core/Cell.h"
#include "core/Map.h"
#include "core/Sheet.h"
#include "ui/Selection.h"
#include "ui/commands/PivotTableCommand.h"

#include <KLocalizedString>
#include <KMessageBox>

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <utility>

using namespace Calligra::Sheets;

PivotTableOptions::PivotTableOptions(Selection *selection)
    : m_selection(selection)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    m_selectionNotice = new QLabel(i18nc("Pivot table tool prompt", "Select a cell in a pivot table."), this);
    m_selectionNotice->setWordWrap(true);
    layout->addWidget(m_selectionNotice);

    m_importedNotice = new QLabel(i18nc("Pivot table sidebar message", "Editing and refreshing imported pivot tables is currently unavailable."), this);
    m_importedNotice->setWordWrap(true);
    layout->addWidget(m_importedNotice);
    m_editor = new QWidget(this);
    layout->addWidget(m_editor);
    layout->addStretch(1);
    layout = new QVBoxLayout(m_editor);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    const auto addHeading = [&](const QString &title) {
        auto *heading = new QLabel(title, m_editor);
        auto palette = heading->palette();
        auto foreground = palette.color(QPalette::WindowText);
        foreground.setAlphaF(0.8);
        palette.setColor(QPalette::WindowText, foreground);
        heading->setPalette(palette);
        layout->addWidget(heading);

        auto *separator = new QFrame(m_editor);
        separator->setFrameStyle(QFrame::HLine);
        separator->setFixedHeight(1);
        layout->addWidget(separator);
    };
    addHeading(i18nc("Pivot table sidebar heading", "Source"));
    m_source = new QLabel(m_editor);
    m_source->setWordWrap(true);
    m_source->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_source);

    layout->addSpacing(2);
    addHeading(i18nc("Pivot table sidebar heading", "Rows"));
    m_rowFields = new QVBoxLayout;
    m_rowFields->setSpacing(4);
    layout->addLayout(m_rowFields);
    layout->addSpacing(2);
    addHeading(i18nc("Pivot table sidebar heading", "Columns"));
    m_columnFields = new QVBoxLayout;
    m_columnFields->setSpacing(4);
    layout->addLayout(m_columnFields);

    layout->addSpacing(2);
    addHeading(i18nc("Pivot table sidebar heading", "Values"));
    m_measure = new QListWidget(m_editor);
    m_measure->setAccessibleName(i18nc("Pivot table value field list", "Value fields"));
    m_measure->setMaximumHeight(m_measure->fontMetrics().height() * 5);
    m_measure->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_measure);
    auto *valueButtons = new QHBoxLayout;
    m_addMeasure = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add")), i18nc("Pivot table layout button", "Add"), m_editor);
    m_removeMeasure = new QPushButton(QIcon::fromTheme(QStringLiteral("list-remove")), i18nc("Pivot table layout button", "Remove"), m_editor);
    valueButtons->addStretch();
    valueButtons->addWidget(m_addMeasure);
    valueButtons->addWidget(m_removeMeasure);
    layout->addLayout(valueButtons);

    layout->addSpacing(2);
    addHeading(i18nc("Pivot table sidebar heading", "Grand Totals"));
    auto *totals = new QHBoxLayout;
    m_rowTotals = new QCheckBox(i18nc("Pivot table layout option", "Rows"), m_editor);
    m_columnTotals = new QCheckBox(i18nc("Pivot table layout option", "Columns"), m_editor);
    totals->addWidget(m_rowTotals);
    totals->addWidget(m_columnTotals);
    totals->addStretch();
    layout->addLayout(totals);

    m_refresh = new QPushButton(QIcon::fromTheme(QStringLiteral("view-refresh")), i18nc("Pivot table sidebar button", "Refresh Pivot Table"), m_editor);
    layout->addWidget(m_refresh);
    layout->addStretch(1);

    m_updateTimer = new QTimer(this);
    m_updateTimer->setSingleShot(true);
    m_updateTimer->setInterval(250);
    connect(m_updateTimer, &QTimer::timeout, this, [this] {
        updatePivot(true);
    });
    const auto scheduleUpdate = [this](int) {
        if (m_sheet)
            m_updateTimer->start();
    };
    connect(m_rowTotals, &QCheckBox::toggled, this, scheduleUpdate);
    connect(m_columnTotals, &QCheckBox::toggled, this, scheduleUpdate);
    connect(m_measure, &QListWidget::itemDoubleClicked, this, [this] {
        editMeasure(false);
    });
    connect(m_addMeasure, &QPushButton::clicked, this, [this] {
        editMeasure(true);
    });
    connect(m_removeMeasure, &QPushButton::clicked, this, [this] {
        updatePivot(true, -1);
    });
    connect(m_refresh, &QPushButton::clicked, this, [this] {
        updatePivot(m_updateTimer->isActive());
    });
    connect(m_selection, &Selection::changed, this, [this] {
        updateForSelection();
    });
    connect(m_selection, &Selection::activeSheetChanged, this, [this] {
        updateForSelection();
    });
    updateForSelection();
}

void PivotTableOptions::updateForSelection()
{
    Selection *selection = m_selection;
    Sheet *sheet = selection && !selection->referenceSelectionMode() ? selection->activeSheet() : nullptr;
    const auto ranges = sheet ? selection->rects() : QList<QRect>();
    const auto touchesSelection = [&ranges](const QRect &outputRange) {
        for (const QRect &range : ranges) {
            if (range.intersects(outputRange))
                return true;
        }
        return false;
    };

    const auto *pivot = sheet ? sheet->pivotTableIn(ranges) : nullptr;
    const bool editable = pivot != nullptr;
    bool imported = false;
    if (sheet && !editable) {
        const auto importedRanges = sheet->importedPivotRanges();
        for (const QRect &range : importedRanges) {
            if (touchesSelection(range)) {
                imported = true;
                break;
            }
        }
    }

    setPivotSheet(editable ? sheet : nullptr, pivot ? pivot->outputOrigin : QPoint());
    m_editor->setVisible(editable);
    m_importedNotice->setVisible(imported);
    m_selectionNotice->setVisible(!editable && !imported);
}

void PivotTableOptions::setPivotSheet(Sheet *sheet, QPoint origin, bool force)
{
    if (!force && m_sheet == sheet && m_origin == origin)
        return;
    m_updateTimer->stop();
    m_origin = origin;
    m_sheet = sheet && sheet->pivotTable(origin) ? sheet : nullptr;
    if (!m_sheet) {
        m_source->clear();
        m_fieldLabels.clear();
        m_refresh->setEnabled(false);
        return;
    }

    const QSignalBlocker rowTotalsBlocker(m_rowTotals);
    const QSignalBlocker columnTotalsBlocker(m_columnTotals);
    const QSignalBlocker measureBlocker(m_measure);
    const int selectedMeasure = force ? m_measure->currentRow() : 0;
    const PivotTable &pivot = *m_sheet->pivotTable(m_origin);
    m_source->setText(Region(pivot.sourceRange, pivot.sourceSheet).name());
    m_fieldLabels.clear();
    if (pivot.sourceSheet && Region::isValid(pivot.sourceRange)) {
        for (int field = 0; field < pivot.sourceRange.width(); ++field) {
            const int column = pivot.sourceRange.left() + field;
            const QString header = Cell(pivot.sourceSheet, column, pivot.sourceRange.top()).displayText();
            const QString label =
                header.isEmpty() ? Cell::columnName(column) : i18nc("Column and header for a pivot field", "%1 — %2", Cell::columnName(column), header);
            m_fieldLabels.append(label);
        }
    }
    const bool writable = !m_sheet->isProtected() && !m_sheet->fullMap()->isProtected();
    QList<int> rows = pivot.additionalRowFields;
    if (pivot.rowField >= 0)
        rows.prepend(pivot.rowField);
    QList<int> columns = pivot.additionalColumnFields;
    if (pivot.columnField >= 0)
        columns.prepend(pivot.columnField);
    populateGrouping(m_rowFields, rows, writable, i18nc("Pivot table grouping dropdown", "Row field"));
    populateGrouping(m_columnFields, columns, writable && pivot.additionalMeasures.isEmpty(), i18nc("Pivot table grouping dropdown", "Column field"));

    m_measure->clear();
    const auto appendMeasure = [this](int field, PivotTable::Function function) {
        const QString label = m_fieldLabels.value(field);
        m_measure->addItem(i18nc("Pivot measure with its aggregation", "%1 (%2)", label, PivotTable::functionLabel(function)));
    };
    appendMeasure(pivot.valueField, pivot.function);
    for (const auto &measure : pivot.additionalMeasures)
        appendMeasure(measure.field, measure.function);
    m_measure->setCurrentRow(std::clamp(selectedMeasure, 0, m_measure->count() - 1));
    m_rowTotals->setChecked(pivot.showRowTotals);
    m_columnTotals->setChecked(pivot.showColumnTotals);
    m_addMeasure->setEnabled(writable && pivot.columnField < 0);
    m_removeMeasure->setEnabled(writable && !pivot.additionalMeasures.isEmpty());
    m_rowTotals->setEnabled(writable);
    m_columnTotals->setEnabled(writable);
    m_refresh->setEnabled(writable);
}

void PivotTableOptions::populateGrouping(QVBoxLayout *layout, const QList<int> &fields, bool enabled, const QString &title)
{
    while (auto *item = layout->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater();
        delete item;
    }

    auto dropdownFields = fields;
    dropdownFields.append(-1);
    for (int current : std::as_const(dropdownFields)) {
        auto *combo = new QComboBox(m_editor);
        combo->setAccessibleName(title);
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->addItem(i18nc("No pivot grouping field", "None"), -1);
        for (int i = 0; i < m_fieldLabels.size(); ++i) {
            if (i == current || !fields.contains(i))
                combo->addItem(m_fieldLabels.at(i), i);
        }
        combo->setCurrentIndex(std::max(0, combo->findData(current)));
        combo->setEnabled(enabled);
        layout->addWidget(combo);
        connect(combo, &QComboBox::currentIndexChanged, this, [this] {
            m_updateTimer->start();
        });
    }
}

QList<int> PivotTableOptions::groupingFields(const QVBoxLayout *layout)
{
    QList<int> fields;
    for (int i = 0; i < layout->count(); ++i) {
        const auto *combo = static_cast<QComboBox *>(layout->itemAt(i)->widget());
        const int field = combo->currentData().toInt();
        if (field >= 0 && !fields.contains(field))
            fields.append(field);
    }
    return fields;
}

void PivotTableOptions::editMeasure(bool add)
{
    if (!m_sheet || m_sheet->isProtected() || m_sheet->fullMap()->isProtected())
        return;
    const auto *pivot = m_sheet->pivotTable(m_origin);
    const int row = m_measure->currentRow();
    if (!pivot || (add ? pivot->columnField >= 0 : row < 0 || row > pivot->additionalMeasures.size()))
        return;

    const auto current = !add && row > 0 ? pivot->additionalMeasures.at(row - 1) : PivotTable::Measure{pivot->valueField, PivotTable::Function::Sum};
    QDialog dialog(this);
    dialog.setWindowTitle(add ? i18nc("Pivot measure dialog", "Add Value Field") : i18nc("Pivot measure dialog", "Edit Value Field"));
    auto *layout = new QFormLayout(&dialog);
    auto *field = new QComboBox(&dialog);
    for (int i = 0; i < m_fieldLabels.size(); ++i)
        field->addItem(m_fieldLabels.at(i), i);
    if (field->count() == 0)
        return;
    field->setCurrentIndex(std::max(0, field->findData(current.field)));
    layout->addRow(i18nc("Pivot measure dialog label", "Field:"), field);
    auto *function = new QComboBox(&dialog);
    for (int i = int(PivotTable::Function::Sum); i <= int(PivotTable::Function::PopulationVariance); ++i)
        function->addItem(PivotTable::functionLabel(PivotTable::Function(i)), i);
    const auto selectedFunction = !add && row == 0 ? pivot->function : current.function;
    function->setCurrentIndex(function->findData(int(selectedFunction)));
    layout->addRow(i18nc("Pivot measure dialog label", "Summarize by:"), function);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttons);
    if (dialog.exec() == QDialog::Accepted)
        updatePivot(true, add ? 1 : 0, PivotTable::Measure{field->currentData().toInt(), PivotTable::Function(function->currentData().toInt())});
}

void PivotTableOptions::updatePivot(bool applyFieldChanges, int measureChange, std::optional<PivotTable::Measure> measure)
{
    if (!m_sheet || !m_sheet->pivotTable(m_origin))
        return;

    m_updateTimer->stop();
    PivotTable definition = *m_sheet->pivotTable(m_origin);
    if (applyFieldChanges) {
        definition.additionalRowFields = groupingFields(m_rowFields);
        definition.additionalColumnFields = groupingFields(m_columnFields);
        definition.rowField = definition.additionalRowFields.isEmpty() ? -1 : definition.additionalRowFields.takeFirst();
        definition.columnField = definition.additionalColumnFields.isEmpty() ? -1 : definition.additionalColumnFields.takeFirst();
        definition.showRowTotals = m_rowTotals->isChecked();
        definition.showColumnTotals = m_columnTotals->isChecked();
        const int index = m_measure->currentRow();
        if (measure && measureChange > 0 && definition.columnField < 0) {
            definition.additionalMeasures.append(*measure);
        } else if (measure && measureChange == 0) {
            if (index > 0 && index <= definition.additionalMeasures.size()) {
                definition.additionalMeasures[index - 1] = *measure;
            } else {
                definition.valueField = measure->field;
                definition.function = measure->function;
            }
        } else if (measureChange < 0 && !definition.additionalMeasures.isEmpty() && index >= 0 && index <= definition.additionalMeasures.size()) {
            if (index > 0) {
                definition.additionalMeasures.removeAt(index - 1);
            } else {
                const auto first = definition.additionalMeasures.takeFirst();
                definition.valueField = first.field;
                definition.function = first.function;
            }
        }
    }

    m_sheet->map()->flushDamages();
    const Value output = definition.summarize();
    if (output.isError()) {
        setPivotSheet(m_sheet, m_origin, true);
        KMessageBox::error(this, i18nc("Pivot table error", "The pivot table could not be calculated. Check its source range."));
        return;
    }

    auto command = std::make_unique<PivotTableCommand>(m_sheet, definition, output);
    if (!command->canUpdate()) {
        setPivotSheet(m_sheet, m_origin, true);
        KMessageBox::error(this, i18nc("Pivot table error", "The pivot table overlaps other cells, merged cells, or protected data."));
        return;
    }
    m_sheet->fullMap()->addCommand(command.release());
    setPivotSheet(m_sheet, m_origin, true);
    if (measureChange > 0)
        m_measure->setCurrentRow(m_measure->count() - 1);
}

namespace
{
class PivotTableTool final : public CellTool
{
public:
    using CellTool::CellTool;

protected:
    QList<QPointer<QWidget>> createOptionWidgets() override
    {
        return {new PivotTableOptions(selection())};
    }
};
}

QString PivotTableToolFactory::idForTool()
{
    return QStringLiteral("SheetsPivotTableTool");
}

bool PivotTableToolFactory::hasPivotSelection(Selection *selection)
{
    Sheet *sheet = selection->referenceSelectionMode() ? nullptr : selection->activeSheet();
    if (!sheet)
        return false;
    const auto outputs = sheet->importedPivotRanges();
    const auto ranges = selection->rects();
    if (sheet->pivotTableIn(ranges))
        return true;
    for (const QRect &selected : ranges) {
        for (const QRect &output : outputs) {
            if (selected.intersects(output))
                return true;
        }
    }
    return false;
}

PivotTableToolFactory::PivotTableToolFactory()
    : KoToolFactoryBase(idForTool())
{
    setToolTip(i18nc("Spreadsheet tool", "Pivot Table"));
    setIconName(QStringLiteral("view-statistics"));
    setToolType(dynamicToolType() + QStringLiteral(",calligrasheets"));
    setPriority(1);
    setActivationShapeId(QStringLiteral("flake/always"));
}

KoToolBase *PivotTableToolFactory::createTool(KoCanvasBase *canvas)
{
    return new PivotTableTool(canvas);
}
