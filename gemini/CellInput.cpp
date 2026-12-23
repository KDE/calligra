/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "CellInput.h"

#include <KoCanvasController.h>
#include <KoToolManager.h>

#include <sheets/core/Cell.h>
#include <sheets/core/Map.h>
#include <sheets/core/Sheet.h>
#include <sheets/engine/Region.h>
#include <sheets/engine/Value.h>
#include <sheets/part/CanvasBase.h>
#include <sheets/ui/Selection.h>
#include <sheets/ui/commands/DataManipulators.h>

using namespace Calligra::Sheets;

CellInput::CellInput(QObject *parent)
    : QObject(parent)
{
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this, [this]() {
        setCanvasController(KoToolManager::instance()->activeCanvasController());
    });
    setCanvasController(KoToolManager::instance()->activeCanvasController());
}

void CellInput::setCanvasController(KoCanvasController *controller)
{
    auto canvas = controller ? dynamic_cast<CanvasBase *>(controller->canvas()) : nullptr;
    Selection *selection = canvas ? canvas->selection() : nullptr;
    if (selection == m_selection) {
        return;
    }

    if (m_selection) {
        disconnect(m_selection, nullptr, this, nullptr);
    }
    disconnect(m_mapConnection);
    m_canvas = canvas;
    m_selection = selection;

    if (m_selection) {
        connect(m_selection, &Selection::changed, this, &CellInput::cellChanged);
        connect(m_selection, &Selection::modified, this, &CellInput::cellChanged);
        connect(m_selection, &Selection::activeSheetChanged, this, &CellInput::cellChanged);
        connect(m_selection, &QObject::destroyed, this, [this]() {
            disconnect(m_mapConnection);
            m_selection = nullptr;
            m_canvas = nullptr;
            Q_EMIT cellChanged();
        });
        if (Sheet *sheet = m_selection->activeSheet()) {
            // Values computed from formulas change after the selection
            m_mapConnection = connect(sheet->map(), &MapBase::damagesFlushed, this, [this]() {
                Q_EMIT cellChanged();
            });
        }
    }
    Q_EMIT cellChanged();
}

bool CellInput::isActive() const
{
    return m_selection && m_selection->activeSheet();
}

QString CellInput::cellName() const
{
    if (!isActive()) {
        return {};
    }
    const QPoint cursor = m_selection->cursor();
    return Cell::name(cursor.x(), cursor.y());
}

QString CellInput::text() const
{
    if (!isActive()) {
        return {};
    }
    return Cell(m_selection->activeSheet(), m_selection->cursor()).userInput();
}

bool CellInput::isReadOnly() const
{
    return !isActive() || m_selection->isProtected();
}

void CellInput::apply(const QString &text)
{
    if (isReadOnly()) {
        return;
    }

    // An open in-cell editor would overwrite the input when closing
    m_selection->emitCloseEditor(false);

    QString input = text;
    if (input.startsWith(QLatin1Char('='))) {
        const qsizetype missing = input.count(QLatin1Char('(')) - input.count(QLatin1Char(')'));
        input += QString(qMax<qsizetype>(0, missing), QLatin1Char(')'));
    }

    Sheet *sheet = m_selection->activeSheet();
    const QPoint cursor = m_selection->cursor();

    auto command = new DataManipulator();
    command->setSheet(sheet);
    command->setValue(Value(input));
    command->setParsing(true);
    command->add(Region(cursor, sheet));
    command->execute(m_canvas);

    m_selection->initialize(QPoint(cursor.x(), cursor.y() + 1), sheet);
}

void CellInput::finishEditing()
{
    if (m_selection) {
        m_selection->emitCloseEditor(true);
    }
}

bool CellInput::goToCell(const QString &name)
{
    if (!isActive()) {
        return false;
    }
    Sheet *sheet = m_selection->activeSheet();
    const Region region = sheet->map()->regionFromName(name.trimmed(), sheet);
    if (!region.isValid()) {
        return false;
    }
    m_selection->initialize(region, sheet);
    return true;
}

#include "moc_CellInput.cpp"
