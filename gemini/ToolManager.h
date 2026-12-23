/*
    SPDX-FileCopyrightText: 2012 Dan Leinir Turthra Jensen <admin@leinir.dk>
    SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QPointF>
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
    Q_INVOKABLE bool startEditingPage(QObject *document, int pageNumber);

    /// Switch between the text and shape tools of a text document, depending on what is at @p position in the view
    Q_INVOKABLE void selectToolAt(const QPointF &position);
    /// Whether @p position in the view of a text document is on the selected shapes or their handles
    Q_INVOKABLE bool isOnSelectedShape(const QPointF &position) const;

Q_SIGNALS:
    void currentToolChanged();

private:
    QString m_currentToolId;
};
