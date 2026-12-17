// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include "TextTool.h"

#include <KoToolFactoryBase.h>

/// Text tool with the table controls, offered while the cursor is in a table.
class TableTool : public TextTool
{
    Q_OBJECT
public:
    explicit TableTool(KoCanvasBase *canvas);

    KoTextEditor *editor()
    {
        return textEditor();
    }

protected:
    QList<QPointer<QWidget>> createOptionWidgets() override;
};

class TableToolFactory : public KoToolFactoryBase
{
public:
    TableToolFactory();

    static QString idForTool();
    /// Whether the application shows the table tool, so the text tool can leave its table controls out.
    static bool isUsedIn(const QString &applicationName);

    KoToolBase *createTool(KoCanvasBase *canvas) override;
};
