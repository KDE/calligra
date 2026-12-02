/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "ApplicationController.h"

#include <QJsonObject>
#include <QMimeDatabase>

#include <KLocalizedString>

#include <KPrDocument.h>
#include <KoDocument.h>
#include <KoDocumentEntry.h>
#include <KoFilterManager.h>
#include <KoPart.h>
#include <kundo2stack.h>

#include "DocumentManager.h"
#include "RecentFileManager.h"
#include "Settings.h"

ApplicationController::ApplicationController(QObject *parent)
    : QObject(parent)
{
    connect(DocumentManager::instance(), &DocumentManager::documentChanged, this, [this]() {
        setDocument(DocumentManager::instance()->document());
    });
    connect(DocumentManager::instance(), &DocumentManager::documentSaved, this, &ApplicationController::windowTitleChanged);
    // The document is still being destroyed when this is emitted, so wait for it to be gone.
    connect(
        DocumentManager::instance(),
        &DocumentManager::aboutToDeleteDocument,
        this,
        [this]() {
            setDocument(DocumentManager::instance()->document());
        },
        Qt::QueuedConnection);
}

ApplicationController::~ApplicationController() = default;

void ApplicationController::setDocument(KoDocument *document)
{
    if (m_document == document) {
        return;
    }

    if (m_document) {
        disconnect(m_document, nullptr, this, nullptr);
        disconnect(m_document->undoStack(), nullptr, this, nullptr);
    }

    m_document = document;

    if (m_document) {
        connect(m_document, &KoDocument::modified, this, &ApplicationController::windowTitleChanged);
        connect(m_document->undoStack(), &KUndo2QStack::canUndoChanged, this, &ApplicationController::undoStateChanged);
        connect(m_document->undoStack(), &KUndo2QStack::canRedoChanged, this, &ApplicationController::undoStateChanged);
    }

    Q_EMIT windowTitleChanged();
    Q_EMIT undoStateChanged();
}

void ApplicationController::setDocAndPart(QObject *document, QObject *part)
{
    DocumentManager::instance()->setDocAndPart(qobject_cast<KoDocument *>(document), qobject_cast<KoPart *>(part));
    setDocument(DocumentManager::instance()->document());
}

QString ApplicationController::windowTitle() const
{
    if (!m_document) {
        return {};
    }

    const QUrl url = m_document->url();
    QString fileName = url.fileName();
    if (url.scheme() == QLatin1String("temp") || url.isEmpty()) {
        fileName = i18nc("@title:window name of a document which was not saved yet", "Untitled");
    }

    if (m_document->isModified()) {
        return i18nc("@title:window %1 is the document name", "%1 [modified]", fileName);
    }
    return fileName;
}

bool ApplicationController::canUndo() const
{
    return m_document && m_document->undoStack()->canUndo();
}

bool ApplicationController::canRedo() const
{
    return m_document && m_document->undoStack()->canRedo();
}

void ApplicationController::undo()
{
    if (m_document) {
        m_document->undoStack()->undo();
    }
}

void ApplicationController::redo()
{
    if (m_document) {
        m_document->undoStack()->redo();
    }
}

bool ApplicationController::isDocumentModified() const
{
    return m_document && m_document->isModified();
}

QString ApplicationController::urlToLocalFile(const QUrl &url) const
{
    return url.toLocalFile();
}

QStringList ApplicationController::openFileNameFilters() const
{
    QStringList mimeTypes;
    for (const char *nativeMimeType : {WORDS_MIME_TYPE, STAGE_MIME_TYPE}) {
        const KoDocumentEntry entry = KoDocumentEntry::queryByMimeType(QString::fromLatin1(nativeMimeType));
        if (entry.isEmpty()) {
            continue;
        }
        const QStringList extraMimeTypes = entry.metaData().value(QStringLiteral("X-KDE-ExtraNativeMimeTypes")).toString().split(QLatin1Char(','));
        mimeTypes << KoFilterManager::mimeFilter(nativeMimeType, KoFilterManager::Import, extraMimeTypes);
    }
    mimeTypes.removeDuplicates();

    QMimeDatabase db;
    QStringList allPatterns;
    QStringList filters;
    for (const QString &name : std::as_const(mimeTypes)) {
        const QMimeType mimeType = db.mimeTypeForName(name);
        if (!mimeType.isValid() || mimeType.globPatterns().isEmpty()) {
            continue;
        }
        allPatterns << mimeType.globPatterns();
        filters << mimeType.filterString();
    }
    allPatterns.removeDuplicates();

    filters.prepend(i18nc("@item:inlistbox file dialog filter", "All Supported Documents (%1)", allPatterns.join(QLatin1Char(' '))));
    return filters;
}

bool ApplicationController::hasFileName() const
{
    return m_document && m_document->url().isLocalFile();
}

bool ApplicationController::save()
{
    if (!hasFileName()) {
        return false;
    }
    return DocumentManager::instance()->save();
}

bool ApplicationController::saveAs(const QUrl &url)
{
    if (!m_document || !url.isLocalFile()) {
        return false;
    }

    // Save synchronously: the caller may close the document right afterwards
    m_document->setOutputMimeType(m_document->nativeFormatMimeType());
    if (!m_document->saveAs(url)) {
        return false;
    }

    const QString fileName = url.toLocalFile();
    DocumentManager::instance()->settingsManager()->setCurrentFile(fileName);
    DocumentManager::instance()->recentFileManager()->addRecent(fileName);
    Q_EMIT windowTitleChanged();
    return true;
}

void ApplicationController::discardChanges()
{
    if (m_document) {
        m_document->removeAutoSaveFiles();
        m_document->setModified(false);
    }
}

QStringList ApplicationController::saveFileNameFilters() const
{
    if (!m_document) {
        return {};
    }
    const QMimeType mimeType = QMimeDatabase().mimeTypeForName(QString::fromLatin1(m_document->nativeFormatMimeType()));
    if (!mimeType.isValid()) {
        return {};
    }
    return {mimeType.filterString()};
}
