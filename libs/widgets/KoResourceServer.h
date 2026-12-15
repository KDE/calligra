/*  This file is part of the KDE project
    SPDX-FileCopyrightText: 1999 Matthias Elter <elter@kde.org>
    SPDX-FileCopyrightText: 2003 Patrick Julien <freak@codepimps.org>
    SPDX-FileCopyrightText: 2005 Sven Langkamp <sven.langkamp@gmail.com>
    SPDX-FileCopyrightText: 2007 Jan Hambrecht <jaham@gmx.net>
    SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>

    SPDX-License-Identifier: LGPL-2.1-or-later
 */

#ifndef KORESOURCESERVER_H
#define KORESOURCESERVER_H

#include <QHash>
#include <QList>
#include <QObject>
#include <QStringList>

#include "KoResource.h"
#include "kowidgets_export.h"

/**
 * Loads resources of one type (gradients, patterns, palettes, ...) from the
 * resource directories and keeps track of user added and removed ones.
 *
 * The server owns its resources.
 */
class KOWIDGETS_EXPORT KoResourceServerBase : public QObject
{
    Q_OBJECT
public:
    /**
     * @param type the resource type used with KoResourcePaths
     * @param extensions colon separated file name patterns, e.g. "*.kgr:*.svg"
     */
    KoResourceServerBase(const QString &type, const QString &extensions);
    ~KoResourceServerBase() override;

    QString type() const;
    QString extensions() const;

    /// Loads all resource files found in the resource directories that are not blacklisted
    void loadResources();

    /// All resources, in display order
    QList<KoResource *> resourceList() const;
    int resourceCount() const;

    /**
     * Adds a resource and takes ownership of it; on failure the caller keeps it.
     * @param save saves the resource to its file name first
     * @param infront inserts the resource at the beginning of the list
     */
    bool addResource(KoResource *resource, bool save = true, bool infront = false);

    /// Removes and deletes the resource
    bool removeResourceFromServer(KoResource *resource);

    /// Removes and deletes the resource, and hides its file in future sessions
    bool removeResourceAndBlacklist(KoResource *resource);

    /// Loads a resource from @p filename and adds it, copying it to the save location if @p fileCreation is set
    bool importResourceFile(const QString &filename, bool fileCreation = true);

    KoResource *resourceByFilename(const QString &filename) const;
    KoResource *resourceByName(const QString &name) const;

    /// Notifies views that @p resource has changed
    void updateResource(KoResource *resource);

    /// The directory where user resources are saved
    QString saveLocation() const;

Q_SIGNALS:
    void resourceAdded(KoResource *resource);
    void removingResource(KoResource *resource);
    void resourceChanged(KoResource *resource);

protected:
    /// Creates an unloaded resource for @p filename, or nullptr if the file is not supported
    virtual KoResource *createResource(const QString &filename) = 0;

    /// Whether @p resource has the type this server manages
    virtual bool acceptsResource(KoResource *resource) const = 0;

    /// Orders the loaded resources; by default case-insensitively by name
    virtual QList<KoResource *> sortedResources() const;

private:
    void takeResource(KoResource *resource);
    QStringList readBlackListFile() const;
    void writeBlackListFile() const;

    const QString m_type;
    const QString m_extensions;
    QList<KoResource *> m_resources;
    QHash<QString, KoResource *> m_resourcesByName;
    QHash<QString, KoResource *> m_resourcesByFilename;
    QString m_blackListFile;
    QStringList m_blackListFileNames;
};

/// Typed access to a resource server for resources of type T
template<class T>
class KoResourceServer : public KoResourceServerBase
{
public:
    using KoResourceServerBase::KoResourceServerBase;

    QList<T *> resources() const
    {
        QList<T *> result;
        const QList<KoResource *> resources = resourceList();
        result.reserve(resources.size());
        for (KoResource *resource : resources) {
            result.append(static_cast<T *>(resource));
        }
        return result;
    }

    T *resourceByFilename(const QString &filename) const
    {
        return static_cast<T *>(KoResourceServerBase::resourceByFilename(filename));
    }

    T *resourceByName(const QString &name) const
    {
        return static_cast<T *>(KoResourceServerBase::resourceByName(name));
    }

protected:
    bool acceptsResource(KoResource *resource) const override
    {
        return dynamic_cast<T *>(resource);
    }
};

/// A resource server creating resources with the T(filename) constructor
template<class T>
class KoResourceServerSimpleConstruction : public KoResourceServer<T>
{
public:
    using KoResourceServer<T>::KoResourceServer;

protected:
    KoResource *createResource(const QString &filename) override
    {
        return new T(filename);
    }
};

#endif // KORESOURCESERVER_H
