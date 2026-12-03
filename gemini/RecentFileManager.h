/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2012 Boudewijn Rempt <boud@kogmbh.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef RECENTFILEMANAGER_H
#define RECENTFILEMANAGER_H

#include <QObject>
#include <qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

/**
 * @brief The RecentFileManager class keeps track of recent files
 */
class RecentFileManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    static RecentFileManager *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);
    static RecentFileManager *instance();

    explicit RecentFileManager(QObject *parent = nullptr);
    ~RecentFileManager() override;

    /// @return the size of the recent files list
    Q_INVOKABLE int size();

    /// @return the recent file at position index or an empty string
    QString recentFile(int index) const;

    /// @return the recent filename at position index or an empty string
    QString recentFileName(int index) const;

    /// @return the list of filenames without their paths
    QStringList recentFileNames() const;

    /// @return the list of recent files with their paths
    QStringList recentFiles() const;

Q_SIGNALS:

    void recentFilesListChanged();

public Q_SLOTS:

    /// add the given filename to the front of the list of recent filenames
    void addRecent(const QString &_url);

    /// remove the given filename from the list of recent filenames
    void removeRecent(const QString &url);

private:
    class Private;
    Private *d;
};

#endif // FILEMANAGER_H
