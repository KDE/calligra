// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TableTool.h"

#include "TextShape.h"
#include "dialogs/SimpleTableWidget.h"
#include "dialogs/TableLayoutWidget.h"

#include <KLocalizedString>

namespace
{
const auto tableToolType = QStringLiteral("calligrawords,calligraauthor");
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

    return {structure, layout};
}

TableToolFactory::TableToolFactory()
    : KoToolFactoryBase(idForTool())
{
    setToolTip(i18nc("@info:tooltip", "Table"));
    setToolType(tableToolType);
    setIconName(QStringLiteral("insert-table"));
    setPriority(15);
    setActivationShapeId(TextShape_SHAPEID);
}

QString TableToolFactory::idForTool()
{
    return QStringLiteral("TextTableTool_ID");
}

bool TableToolFactory::isUsedIn(const QString &applicationName)
{
    return tableToolType.split(QLatin1Char(',')).contains(applicationName);
}

KoToolBase *TableToolFactory::createTool(KoCanvasBase *canvas)
{
    return new TableTool(canvas);
}
