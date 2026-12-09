/* This file is part of the KDE project
   SPDX-FileCopyrightText: 1998-2022 The Calligra Team <calligra-devel@kde.org>
   SPDX-FileCopyrightText: 2022 Tomas Mecir <mecirt@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "Pivot.h"

#include "commands/PivotTableCommand.h"
#include "commands/SheetCommands.h"
#include "core/Map.h"
#include "core/Sheet.h"

#include <KLocalizedString>
#include <KMessageBox>
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>

#include <algorithm>
#include <memory>

using namespace Calligra::Sheets;

namespace
{

bool updatePivot(Sheet *target, PivotTable definition, QWidget *parent)
{
    // Apply pending source edits and their recalculation before taking the snapshot.
    target->map()->flushDamages();
    const Value output = definition.summarize();
    if (output.isError()) {
        KMessageBox::error(parent, i18nc("Pivot table error", "The pivot table could not be calculated. Check its source range."));
        return false;
    }
    auto command = std::make_unique<PivotTableCommand>(target, definition, output);
    if (!command->canUpdate()) {
        KMessageBox::error(parent, i18nc("Pivot table error", "The pivot table overlaps other cells, merged cells, or protected data."));
        return false;
    }
    target->fullMap()->addCommand(command.release());
    return true;
}

std::optional<PivotTable> configurePivot(Sheet *sheet, PivotTable definition, QWidget *parent, Sheet **destination = nullptr)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(!destination ? i18nc("Pivot table dialog title", "Edit Pivot Table") : i18nc("Pivot table dialog title", "Create Pivot Table"));
    auto *layout = new QFormLayout(&dialog);
    auto *source = new QLineEdit(&dialog);
    if (definition.sourceSheet)
        source->setText(Region(definition.sourceRange, definition.sourceSheet).name());
    source->setPlaceholderText(i18nc("Pivot source range example", "Sheet1!A1:D20"));
    layout->addRow(i18nc("Pivot configuration label", "Source range:"), source);
    QLineEdit *destinationCell = nullptr;
    if (destination) {
        destinationCell = new QLineEdit(&dialog);
        destinationCell->setPlaceholderText(i18nc("Pivot destination placeholder", "Leave blank to create a new sheet"));
        layout->addRow(i18nc("Pivot configuration label", "Destination cell:"), destinationCell);
    }
    auto *rows = new QComboBox(&dialog);
    auto *columns = new QComboBox(&dialog);
    auto *values = new QComboBox(&dialog);
    auto *function = new QComboBox(&dialog);
    layout->addRow(i18nc("Pivot configuration label", "Row field:"), rows);
    layout->addRow(i18nc("Pivot configuration label", "Column field:"), columns);
    layout->addRow(i18nc("Pivot configuration label", "Value field:"), values);
    layout->addRow(i18nc("Pivot configuration label", "Summarize by:"), function);
    for (int i = int(PivotTable::Function::Sum); i <= int(PivotTable::Function::PopulationVariance); ++i)
        function->addItem(PivotTable::functionLabel(PivotTable::Function(i)), i);
    function->setCurrentIndex(function->findData(int(definition.function)));

    const auto loadFields = [&](int rowField, int columnField, int valueField) {
        rows->clear();
        columns->clear();
        values->clear();
        rows->addItem(i18nc("No pivot grouping field", "None"), -1);
        columns->addItem(i18nc("No pivot grouping field", "None"), -1);
        if (!definition.sourceSheet || !Region::isValid(definition.sourceRange) || definition.sourceRange.height() < 2)
            return;
        for (int field = 0; field < definition.sourceRange.width(); ++field) {
            const int column = definition.sourceRange.left() + field;
            const QString label = Cell(definition.sourceSheet, column, definition.sourceRange.top()).displayText();
            const QString name =
                label.isEmpty() ? Cell::columnName(column) : i18nc("Column and header for a pivot field", "%1 — %2", Cell::columnName(column), label);
            rows->addItem(name, field);
            columns->addItem(name, field);
            values->addItem(name, field);
        }
        rows->setCurrentIndex(std::max(0, rows->findData(rowField)));
        columns->setCurrentIndex(std::max(0, columns->findData(columnField)));
        values->setCurrentIndex(std::max(0, values->findData(valueField)));
    };
    loadFields(definition.rowField, definition.columnField, definition.valueField);
    const auto readSource = [&] {
        const Region region = sheet->map()->regionFromName(source->text().trimmed(), sheet);
        auto *sourceSheet = dynamic_cast<Sheet *>(region.firstSheet());
        const QRect range = region.isContiguous() ? region.firstRange() : QRect();
        if (sourceSheet != definition.sourceSheet || range != definition.sourceRange) {
            const bool sameColumns = sourceSheet == definition.sourceSheet && range.left() == definition.sourceRange.left();
            const int rowField = sameColumns ? rows->currentData().toInt() : (range.width() > 1 ? 0 : -1);
            const int columnField = sameColumns ? columns->currentData().toInt() : -1;
            const int valueField = sameColumns && values->currentIndex() >= 0 ? values->currentData().toInt() : (range.width() > 1 ? 1 : 0);
            definition.sourceSheet = sourceSheet;
            definition.sourceRange = range;
            loadFields(rowField, columnField, valueField);
        }
    };
    QObject::connect(source, &QLineEdit::editingFinished, &dialog, readSource);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        readSource();
        definition.rowField = rows->currentData().toInt();
        definition.columnField = columns->currentData().toInt();
        definition.valueField = values->currentIndex() >= 0 ? values->currentData().toInt() : -1;
        definition.function = PivotTable::Function(function->currentData().toInt());
        if (!definition.isValid()) {
            KMessageBox::error(&dialog, i18nc("Pivot table error", "Select a source range with a header row and at least one data row."));
            return;
        }
        if (destinationCell && !destinationCell->text().trimmed().isEmpty()) {
            const Region region = sheet->map()->regionFromName(destinationCell->text().trimmed(), sheet);
            auto *target = dynamic_cast<Sheet *>(region.firstSheet());
            if (!target || !region.isValid() || !region.isContiguous() || region.firstRange().size() != QSize(1, 1)
                || target->pivotTableIn({region.firstRange()})) {
                KMessageBox::error(&dialog, i18nc("Pivot table error", "Choose a single cell outside an existing pivot table."));
                return;
            }
            definition.outputOrigin = region.firstRange().topLeft();
            *destination = target;
        }
        dialog.accept();
    });
    if (dialog.exec() != QDialog::Accepted)
        return std::nullopt;
    return definition;
}
}

Pivot::Pivot(Actions *actions)
    : CellAction(actions, "pivot", i18nc("Data menu action", "Create Pivot Table…"), QIcon(), i18nc("Data action tooltip", "Create or edit a pivot table"))
{
    m_closeEditor = true;
}

void Pivot::updateOnChange(Selection *selection, const Cell &)
{
    action()->setText(selection->activeSheet() && selection->activeSheet()->pivotTableIn(selection->rects())
                          ? i18nc("Data menu action", "Edit Pivot Table…")
                          : i18nc("Data menu action", "Create Pivot Table…"));
}

void Pivot::execute(Selection *selection, Sheet *sheet, QWidget *canvasWidget)
{
    if (const auto *pivot = sheet->pivotTableIn(selection->rects())) {
        if (sheet->isProtected())
            return;
        if (auto definition = configurePivot(sheet, *pivot, canvasWidget))
            updatePivot(sheet, *definition, canvasWidget);
        return;
    }
    Map *map = sheet->fullMap();
    if (map->isProtected()) {
        KMessageBox::error(canvasWidget, i18nc("Pivot table error", "A pivot sheet cannot be added to a protected workbook."));
        return;
    }

    PivotTable initial;
    initial.sourceSheet = sheet;
    initial.sourceRange = selection->lastRange();
    initial.rowField = initial.sourceRange.width() > 1 ? 0 : -1;
    initial.valueField = initial.sourceRange.width() > 1 ? 1 : 0;
    Sheet *destination = nullptr;
    auto definition = configurePivot(sheet, initial, canvasWidget, &destination);
    if (!definition)
        return;
    if (destination) {
        if (updatePivot(destination, *definition, canvasWidget))
            selection->emitVisibleSheetRequested(destination);
        return;
    }
    map->flushDamages();
    const Value output = definition->summarize();
    if (output.isError()) {
        KMessageBox::error(canvasWidget, i18nc("Pivot table error", "The pivot table could not be calculated. Check its source range."));
        return;
    }

    QString name = i18nc("Default pivot result sheet name", "Pivot Table");
    for (int index = 2; map->findSheet(name); ++index)
        name = i18nc("Numbered pivot result sheet name", "Pivot Table %1", index);
    auto *target = static_cast<Sheet *>(map->createSheet(name));
    definition->outputSize = QSize(output.columns(), output.rows());
    target->setPivotTable(*definition);
    for (unsigned row = 0; row < output.rows(); ++row) {
        for (unsigned column = 0; column < output.columns(); ++column)
            Cell(target, column + 1, row + 1).setCellValue(output.element(column, row));
    }
    auto *command = new AddSheetCommand(target);
    command->setText(kundo2_i18nc("Undo action", "Create Pivot Table"));
    map->addCommand(command);
    selection->emitVisibleSheetRequested(target);
}

RefreshPivot::RefreshPivot(Actions *actions)
    : CellAction(actions,
                 "refreshPivot",
                 i18nc("Data menu action", "Refresh Pivot Table"),
                 QIcon::fromTheme(QStringLiteral("view-refresh")),
                 i18nc("Data action tooltip", "Recalculate the pivot table from its source range"))
{
    m_closeEditor = true;
}

bool RefreshPivot::enabledForSelection(Selection *selection, const Cell &)
{
    Sheet *sheet = selection->activeSheet();
    return sheet && sheet->pivotTableIn(selection->rects()) && !sheet->isProtected();
}

void RefreshPivot::execute(Selection *selection, Sheet *sheet, QWidget *canvasWidget)
{
    if (const auto *pivot = sheet->pivotTableIn(selection->rects()); pivot && !sheet->isProtected())
        updatePivot(sheet, *pivot, canvasWidget);
}
