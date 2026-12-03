/*
    SPDX-FileCopyrightText: 2012 Dan Leinir Turthra Jensen <admin@leinir.dk>
    SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

/**
 * Switches between and reports the Calligra tools of the active canvas.
 */
class ToolManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString currentToolId READ currentToolId NOTIFY currentToolChanged)

public:
    explicit ToolManager(QObject *parent = nullptr);

    QString currentToolId() const;

    Q_INVOKABLE void requestToolChange(const QString &toolId);

Q_SIGNALS:
    void currentToolChanged();

private:
    QString m_currentToolId;
};
