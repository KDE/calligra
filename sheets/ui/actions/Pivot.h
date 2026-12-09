/* This file is part of the KDE project
   SPDX-FileCopyrightText: 1998-2023 The Calligra Team <calligra-devel@kde.org>
   SPDX-FileCopyrightText: 2023 Tomas Mecir <mecirt@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "CellAction.h"

namespace Calligra::Sheets
{

class Pivot : public CellAction
{
public:
    explicit Pivot(Actions *actions);
    void updateOnChange(Selection *selection, const Cell &activeCell) override;

protected:
    void execute(Selection *selection, Sheet *sheet, QWidget *canvasWidget) override;
};

class RefreshPivot : public CellAction
{
public:
    explicit RefreshPivot(Actions *actions);

protected:
    bool enabledForSelection(Selection *selection, const Cell &activeCell) override;
    void execute(Selection *selection, Sheet *sheet, QWidget *canvasWidget) override;
};

}
