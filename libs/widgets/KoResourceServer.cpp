/*  This file is part of the KDE project
    SPDX-FileCopyrightText: 1999 Matthias Elter <elter@kde.org>
    SPDX-FileCopyrightText: 2003 Patrick Julien <freak@codepimps.org>
    SPDX-FileCopyrightText: 2005 Sven Langkamp <sven.langkamp@gmail.com>
    SPDX-FileCopyrightText: 2007 Jan Hambrecht <jaham@gmx.net>
    SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>

    SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "KoResourceServer.h"

#include "KoResourcePaths.h"
#include "WidgetsDebug.h"

#include <QDir>
#include <QDomDocument>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <QTemporaryFile>
#include <QTextStream>

KoResourceServerBase::KoResourceServerBase(const QString &type, const QString &extensions)
    : m_type(type)
    , m_extensions(extensions)
    , m_blackListFile(KoResourcePaths::locateLocal("data", QStringLiteral("calligra/") + type + QStringLiteral(".blacklist")))
{
    m_blackListFileNames = readBlackListFile();
}

KoResourceServerBase::~KoResourceServerBase()
{
    qDeleteAll(m_resources);
}

QString KoResourceServerBase::type() const
{
    return m_type;
}

QString KoResourceServerBase::extensions() const
{
    return m_extensions;
}

QString KoResourceServerBase::saveLocation() const
{
    return KoResourcePaths::saveLocation(m_type.toLatin1());
}

void KoResourceServerBase::loadResources()
{
    QStringList fileNames;
    const QStringList extensionList = m_extensions.split(QLatin1Char(':'));
    for (const QString &extension : extensionList) {
        fileNames += KoResourcePaths::findAllResources(m_type.toLatin1(), extension, KoResourcePaths::Recursive | KoResourcePaths::NoDuplicates);
    }

    const QString location = saveLocation();
    QSet<QString> uniqueFiles;
    for (const QString &path : std::as_const(fileNames)) {
        if (m_blackListFileNames.contains(path)) {
            continue;
        }
        // A user copy in the save location shadows a system file with the same name
        const QString fileName = path.startsWith(location) ? path.mid(location.length()) : QFileInfo(path).fileName();
        if (uniqueFiles.contains(fileName)) {
            continue;
        }
        uniqueFiles.insert(fileName);

        KoResource *resource = createResource(path);
        if (!resource) {
            continue;
        }
        if (!resource->load() || !resource->valid() || resource->md5().isEmpty()) {
            warnWidgets << "Loading resource" << path << "failed";
            delete resource;
            continue;
        }
        if (resource->name().isEmpty()) {
            resource->setName(fileName);
        }
        if (m_resourcesByName.contains(resource->name())) {
            resource->setName(resource->name() + QLatin1Char('(') + resource->shortFilename() + QLatin1Char(')'));
        }
        m_resourcesByName.insert(resource->name(), resource);
        m_resourcesByFilename.insert(resource->shortFilename(), resource);
        m_resources.append(resource);
    }

    m_resources = sortedResources();
    for (KoResource *resource : std::as_const(m_resources)) {
        Q_EMIT resourceAdded(resource);
    }
}

QList<KoResource *> KoResourceServerBase::sortedResources() const
{
    QMap<QString, KoResource *> sortedNames;
    for (KoResource *resource : m_resources) {
        sortedNames.insert(resource->name().toLower(), resource);
    }
    return sortedNames.values();
}

QList<KoResource *> KoResourceServerBase::resourceList() const
{
    return m_resources;
}

int KoResourceServerBase::resourceCount() const
{
    return m_resources.size();
}

bool KoResourceServerBase::addResource(KoResource *resource, bool save, bool infront)
{
    if (!resource->valid() || !acceptsResource(resource)) {
        warnWidgets << "Tried to add an invalid resource!";
        return false;
    }

    if (save) {
        const QFileInfo fileInfo(resource->filename());
        QDir().mkpath(fileInfo.path());

        if (fileInfo.exists()) {
            QTemporaryFile file(fileInfo.path() + QLatin1Char('/') + fileInfo.baseName() + QStringLiteral("XXXXXX.") + fileInfo.suffix());
            file.setAutoRemove(false);
            if (file.open()) {
                resource->setFilename(file.fileName());
            }
        }

        if (!resource->save()) {
            warnWidgets << "Could not save resource!";
            return false;
        }
    }

    Q_ASSERT(!resource->filename().isEmpty() || !resource->name().isEmpty());
    if (resource->filename().isEmpty()) {
        resource->setFilename(resource->name());
    } else if (resource->name().isEmpty()) {
        resource->setName(resource->filename());
    }

    m_resourcesByFilename.insert(resource->shortFilename(), resource);
    m_resourcesByName.insert(resource->name(), resource);
    if (infront) {
        m_resources.prepend(resource);
    } else {
        m_resources.append(resource);
    }

    Q_EMIT resourceAdded(resource);
    return true;
}

void KoResourceServerBase::takeResource(KoResource *resource)
{
    m_resourcesByName.remove(resource->name());
    m_resourcesByFilename.remove(resource->shortFilename());
    m_resources.removeOne(resource);
    Q_EMIT removingResource(resource);
}

bool KoResourceServerBase::removeResourceFromServer(KoResource *resource)
{
    if (!m_resources.contains(resource)) {
        return false;
    }
    takeResource(resource);
    delete resource;
    return true;
}

bool KoResourceServerBase::removeResourceAndBlacklist(KoResource *resource)
{
    if (!m_resources.contains(resource)) {
        return false;
    }
    takeResource(resource);
    m_blackListFileNames.append(resource->filename());
    writeBlackListFile();
    delete resource;
    return true;
}

bool KoResourceServerBase::importResourceFile(const QString &filename, bool fileCreation)
{
    const QFileInfo fi(filename);
    if (!fi.exists() || fi.size() == 0) {
        return false;
    }

    KoResource *resource = createResource(filename);
    if (!resource) {
        return false;
    }
    resource->load();
    if (!resource->valid()) {
        warnWidgets << "Import failed! Resource is not valid";
        delete resource;
        return false;
    }

    if (fileCreation) {
        const QString location = saveLocation();
        Q_ASSERT(!resource->defaultFileExtension().isEmpty());
        Q_ASSERT(!location.isEmpty());

        QFileInfo fileInfo(location + fi.baseName() + resource->defaultFileExtension());
        for (int i = 1; fileInfo.exists(); ++i) {
            fileInfo.setFile(location + fi.baseName() + QString::number(i) + resource->defaultFileExtension());
        }
        resource->setFilename(fileInfo.filePath());
    }

    if (!addResource(resource)) {
        delete resource;
        return false;
    }
    return true;
}

KoResource *KoResourceServerBase::resourceByFilename(const QString &filename) const
{
    return m_resourcesByFilename.value(filename);
}

KoResource *KoResourceServerBase::resourceByName(const QString &name) const
{
    return m_resourcesByName.value(name);
}

void KoResourceServerBase::updateResource(KoResource *resource)
{
    Q_EMIT resourceChanged(resource);
}

QStringList KoResourceServerBase::readBlackListFile() const
{
    QStringList filenameList;

    QFile f(m_blackListFile);
    if (!f.open(QIODevice::ReadOnly)) {
        return filenameList;
    }

    QDomDocument doc;
    if (!doc.setContent(&f)) {
        warnWidgets << "The file could not be parsed.";
        return filenameList;
    }

    const QDomElement root = doc.documentElement();
    if (root.tagName() != QLatin1String("resourceFilesList")) {
        warnWidgets << "The file doesn't seem to be of interest.";
        return filenameList;
    }

    for (QDomElement file = root.firstChildElement(QStringLiteral("file")); !file.isNull(); file = file.nextSiblingElement(QStringLiteral("file"))) {
        const QDomElement name = file.firstChildElement(QStringLiteral("name"));
        if (!name.isNull()) {
            filenameList.append(name.text().replace(QLatin1Char('~'), QDir::homePath()));
        }
    }

    return filenameList;
}

void KoResourceServerBase::writeBlackListFile() const
{
    QDir().mkpath(QFileInfo(m_blackListFile).path());
    QFile f(m_blackListFile);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        warnWidgets << "Cannot write meta information to" << m_blackListFile;
        return;
    }

    QDomDocument doc(QStringLiteral("m_blackListFile"));
    doc.appendChild(doc.createProcessingInstruction(QStringLiteral("xml"), QStringLiteral("version=\"1.0\" encoding=\"UTF-8\"")));
    QDomElement root = doc.createElement(QStringLiteral("resourceFilesList"));
    doc.appendChild(root);

    for (QString filename : m_blackListFileNames) {
        QDomElement fileEl = doc.createElement(QStringLiteral("file"));
        QDomElement nameEl = doc.createElement(QStringLiteral("name"));
        nameEl.appendChild(doc.createTextNode(filename.replace(QDir::homePath(), QStringLiteral("~"))));
        fileEl.appendChild(nameEl);
        root.appendChild(fileEl);
    }

    QTextStream(&f) << doc.toString();
}
