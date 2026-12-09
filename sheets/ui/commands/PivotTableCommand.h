// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include "DataManipulators.h"
#include "core/PivotTable.h"

#include <optional>

namespace Calligra::Sheets
{

class CALLIGRA_SHEETS_UI_EXPORT PivotTableCommand : public AbstractDataManipulator
{
public:
    PivotTableCommand(Sheet *target, PivotTable definition, Value output);

    bool canUpdate() const;

protected:
    Value newValue(Element *, int column, int row, bool *, Format::Type *) override;
    bool performCommands() override;
    bool performNonCommandActions() override;
    bool undoNonCommandActions() override;

private:
    std::optional<PivotTable> m_previous;
    PivotTable m_definition;
    Value m_output;
    QRect m_newRange;
    QRect m_oldRange;
};

}
