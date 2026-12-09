// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include "core/PivotTable.h"

#include <KoToolFactoryBase.h>

#include <optional>

#include <QPointer>
#include <QStringList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTimer;
class QVBoxLayout;

namespace Calligra::Sheets
{

class Sheet;
class Selection;

class PivotTableOptions final : public QWidget
{
public:
    explicit PivotTableOptions(Selection *selection);

    void updateForSelection();

private:
    void setPivotSheet(Sheet *sheet, QPoint origin = {}, bool force = false);
    void updatePivot(bool applyFieldChanges, int measureChange = 0, std::optional<PivotTable::Measure> measure = std::nullopt);
    void editMeasure(bool add);
    void populateGrouping(QVBoxLayout *layout, const QList<int> &fields, bool enabled, const QString &title);
    static QList<int> groupingFields(const QVBoxLayout *layout);

    QPointer<Selection> m_selection;
    QPointer<Sheet> m_sheet;
    QPoint m_origin;
    QLabel *m_source = nullptr;
    QLabel *m_selectionNotice = nullptr;
    QLabel *m_importedNotice = nullptr;
    QWidget *m_editor = nullptr;
    QStringList m_fieldLabels;
    QVBoxLayout *m_rowFields = nullptr;
    QVBoxLayout *m_columnFields = nullptr;
    QListWidget *m_measure = nullptr;
    QPushButton *m_addMeasure = nullptr;
    QPushButton *m_removeMeasure = nullptr;
    QCheckBox *m_rowTotals = nullptr;
    QCheckBox *m_columnTotals = nullptr;
    QPushButton *m_refresh = nullptr;
    QTimer *m_updateTimer = nullptr;
};

class PivotTableToolFactory final : public KoToolFactoryBase
{
public:
    PivotTableToolFactory();
    static QString idForTool();
    static bool hasPivotSelection(Selection *selection);
    KoToolBase *createTool(KoCanvasBase *canvas) override;
};

}
