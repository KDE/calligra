/*
    SPDX-FileCopyrightText: 2012 Dan Leinir Turthra Jensen <admin@leinir.dk>
    SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ToolManager.h"

#include <KoToolManager.h>

ToolManager::ToolManager(QObject *parent)
    : QObject(parent)
{
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this, [this]() {
        const QString toolId = KoToolManager::instance()->activeToolId();
        if (toolId != m_currentToolId) {
            m_currentToolId = toolId;
            Q_EMIT currentToolChanged();
        }
    });
}

QString ToolManager::currentToolId() const
{
    return m_currentToolId;
}

void ToolManager::requestToolChange(const QString &toolId)
{
    KoToolManager::instance()->switchToolRequested(toolId);
}
