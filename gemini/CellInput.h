/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QObject>
#include <qqmlregistration.h>

class KoCanvasBase;
class KoCanvasController;

namespace Calligra::Sheets
{
class Selection;
}

/**
 * The input of the current cell of the active spreadsheet, for a formula bar.
 */
class CellInput : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    /// Whether a spreadsheet is active
    Q_PROPERTY(bool active READ isActive NOTIFY cellChanged)
    /// Name of the current cell, such as A1
    Q_PROPERTY(QString cellName READ cellName NOTIFY cellChanged)
    /// What was typed in the current cell, such as a formula
    Q_PROPERTY(QString text READ text NOTIFY cellChanged)
    Q_PROPERTY(bool readOnly READ isReadOnly NOTIFY cellChanged)

public:
    explicit CellInput(QObject *parent = nullptr);

    bool isActive() const;
    QString cellName() const;
    QString text() const;
    bool isReadOnly() const;

    /// Set the input of the current cell to @p text, then go to the cell below
    Q_INVOKABLE void apply(const QString &text);

    /// Close the editor in the cell, keeping what was typed
    Q_INVOKABLE void finishEditing();

    /// Select the cell or range named @p name, returns whether the name is valid
    Q_INVOKABLE bool goToCell(const QString &name);

Q_SIGNALS:
    void cellChanged();

private:
    void setCanvasController(KoCanvasController *controller);

    QMetaObject::Connection m_mapConnection;
    KoCanvasBase *m_canvas = nullptr;
    Calligra::Sheets::Selection *m_selection = nullptr;
};
