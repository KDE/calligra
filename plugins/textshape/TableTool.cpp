// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableTool.h"

#include "TextShape.h"
#include "dialogs/SimpleTableWidget.h"
#include "dialogs/TableCellsWidget.h"
#include "dialogs/TableGeometryWidget.h"
#include "dialogs/TableLayoutWidget.h"
#include "dialogs/TableStyleWidget.h"

#include <KLocalizedString>

#include <QHBoxLayout>
#include <QToolButton>

using namespace Qt::StringLiterals;

namespace
{
const auto tableToolType = u"calligrawords,calligraauthor"_s;
}

TableTool::TableTool(KoCanvasBase *canvas)
    : TextTool(canvas)
{
}

QList<QPointer<QWidget>> TableTool::createOptionWidgets()
{
    auto *structure = new SimpleTableWidget(this, nullptr);
    connect(this, &TextTool::styleManagerChanged, structure, &SimpleTableWidget::setStyleManager);
    connect(structure, &SimpleTableWidget::doneWithFocus, this, &TableTool::returnFocusToCanvas);
    connect(structure, &SimpleTableWidget::tableBorderDataUpdated, this, &TableTool::setTableBorderData);
    structure->setWindowTitle(i18nc("@title:group table sidebar", "Rows, Columns and Borders"));

    auto *layout = new TableLayoutWidget(this, nullptr);
    connect(layout, &TableLayoutWidget::doneWithFocus, this, &TableTool::returnFocusToCanvas);
    layout->setWindowTitle(i18nc("@title:group table sidebar", "Pages"));

    auto *deleteTable = new QToolButton;
    deleteTable->setDefaultAction(action(u"delete_table"_s));
    deleteTable->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    deleteTable->setAutoRaise(true);
    deleteTable->setProperty("koModeBoxHeader", true);
    connect(deleteTable, &QToolButton::clicked, this, &TableTool::returnFocusToCanvas);

    auto *name = new TableNameWidget(this, nullptr);

    auto *style = new TableStyleWidget(this, nullptr);
    connect(style, &TableStyleWidget::doneWithFocus, this, &TableTool::returnFocusToCanvas);
    style->setWindowTitle(i18nc("@title:group table sidebar", "Style"));

    auto *geometry = new TableGeometryWidget(this, nullptr);
    connect(geometry, &TableGeometryWidget::doneWithFocus, this, &TableTool::returnFocusToCanvas);
    geometry->setWindowTitle(i18nc("@title:group table sidebar", "Geometry"));

    auto *cells = new TableCellsWidget(this, nullptr);
    connect(cells, &TableCellsWidget::doneWithFocus, this, &TableTool::returnFocusToCanvas);
    cells->setWindowTitle(i18nc("@title:group table sidebar", "Cells"));

    auto *protection = new QWidget;
    auto *protectionLayout = new QHBoxLayout(protection);
    protectionLayout->setContentsMargins({});
    for (const auto &name : {u"protect_tablecells"_s, u"protect_table"_s}) {
        auto *protect = new QToolButton(protection);
        protect->setDefaultAction(action(name));
        protect->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        protect->setAutoRaise(true);
        connect(protect, &QToolButton::clicked, this, &TableTool::returnFocusToCanvas);
        protectionLayout->addWidget(protect);
    }
    protectionLayout->addStretch();
    protection->setWindowTitle(i18nc("@title:group table sidebar", "Protection"));

    return {deleteTable, name, style, geometry, structure, cells, layout, protection};
}

TableToolFactory::TableToolFactory()
    : KoToolFactoryBase(idForTool())
{
    setToolTip(i18nc("@info:tooltip", "Table"));
    setToolType(tableToolType);
    setIconName(u"insert-table"_s);
    setPriority(15);
    setActivationShapeId(TextShape_SHAPEID);
}

QString TableToolFactory::idForTool()
{
    return u"TextTableTool_ID"_s;
}

bool TableToolFactory::isUsedIn(const QString &applicationName)
{
    return tableToolType.split(u',').contains(applicationName);
}

KoToolBase *TableToolFactory::createTool(KoCanvasBase *canvas)
{
    return new TableTool(canvas);
}
