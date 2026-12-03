/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2012 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Settings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString currentFile READ currentFile WRITE setCurrentFile NOTIFY currentFileChanged)
    Q_PROPERTY(QString currentFileClass READ currentFileClass NOTIFY currentFileChanged)
    Q_PROPERTY(bool temporaryFile READ isTemporaryFile WRITE setTemporaryFile NOTIFY temporaryFileChanged)
    Q_PROPERTY(QString wordsMimeType READ wordsMimeType CONSTANT)
    Q_PROPERTY(QString stageMimeType READ stageMimeType CONSTANT)

public:
    static Settings *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    explicit Settings(QObject *parent = nullptr);
    ~Settings() override;

public Q_SLOTS:

    QString currentFile() const;
    QString currentFileClass() const;
    void setCurrentFile(const QString &fileName);

    bool isTemporaryFile() const;
    void setTemporaryFile(bool temp);

    int mimeTypeToDocumentClass(QString mimeType) const;

    QString wordsMimeType() const;
    QString stageMimeType() const;

Q_SIGNALS:
    void canvasChanged();
    void currentFileChanged();
    void temporaryFileChanged();
    void loadingFinished();

private:
    class Private;
    Private *const d;
};

#endif // SETTINGS_H
