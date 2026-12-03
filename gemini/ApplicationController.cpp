/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "ApplicationController.h"

#include <QFileInfo>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QUrlQuery>

#include <KLocalizedString>

#include <KPrDocument.h>
#include <KPrPdfPrintJob.h>
#include <KWDocument.h>
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoDocument.h>
#include <KoDocumentEntry.h>
#include <KoFilterManager.h>
#include <KoPart.h>
#include <KoToolManager.h>
#include <dialogs/KWPrintingDialog.h>
#include <kundo2stack.h>

#include "RecentFileManager.h"

// Not taken from Calligra Sheets, whose headers need its export macros
#define SHEETS_MIME_TYPE "application/vnd.oasis.opendocument.spreadsheet"

ApplicationController::ApplicationController(QObject *parent)
    : QObject(parent)
{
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
        // The document is still being destroyed when this is emitted, so wait for it to be gone
        connect(
            m_document,
            &QObject::destroyed,
            this,
            [this]() {
                Q_EMIT windowTitleChanged();
                Q_EMIT undoStateChanged();
            },
            Qt::QueuedConnection);
    }

    Q_EMIT windowTitleChanged();
    Q_EMIT undoStateChanged();
}

void ApplicationController::setCurrentDocument(QObject *document)
{
    setDocument(qobject_cast<KoDocument *>(document));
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

QString ApplicationController::checkFileCanBeOpened(const QString &fileName) const
{
    // New documents and templates are not files
    if (fileName.startsWith(QLatin1String("newfile:")) || fileName.startsWith(QLatin1String("template:"))) {
        return {};
    }

    const QFileInfo info(fileName);
    if (!info.exists()) {
        return i18nc("@info", "The file does not exist anymore.");
    }
    if (!info.isReadable()) {
        return i18nc("@info", "You do not have permission to read the file.");
    }

    if (documentClass(fileName).isEmpty()) {
        const QMimeType mimeType = QMimeDatabase().mimeTypeForFile(info);
        return i18nc("@info %1 is a file type", "Calligra Gemini cannot open files of type %1.", mimeType.comment());
    }
    return {};
}

QString ApplicationController::documentClass(const QString &fileName) const
{
    const QUrl url = documentUrl(fileName);
    // New documents and templates say what they are
    const QUrlQuery query(url);
    if (query.hasQueryItem(QStringLiteral("mimetype"))) {
        return query.queryItemValue(QStringLiteral("mimetype"));
    }

    QMimeDatabase db;
    const QMimeType mimeType = url.isLocalFile() ? db.mimeTypeForFile(url.toLocalFile()) : db.mimeTypeForFile(url.path(), QMimeDatabase::MatchExtension);
    const KoDocumentEntry entry = KoDocumentEntry::queryByMimeType(mimeType.name());
    for (const char *nativeMimeType : {WORDS_MIME_TYPE, STAGE_MIME_TYPE, SHEETS_MIME_TYPE}) {
        if (entry.supportsMimeType(QLatin1String(nativeMimeType))) {
            return QLatin1String(nativeMimeType);
        }
    }
    return {};
}

QUrl ApplicationController::documentUrl(const QString &fileName) const
{
    if (fileName.contains(QLatin1String("://"))) {
        return QUrl(fileName);
    }
    return QUrl::fromLocalFile(fileName);
}

bool ApplicationController::fileExists(const QString &fileName) const
{
    return QFileInfo::exists(fileName);
}

QStringList ApplicationController::openFileNameFilters() const
{
    QStringList mimeTypes;
    for (const char *nativeMimeType : {WORDS_MIME_TYPE, STAGE_MIME_TYPE, SHEETS_MIME_TYPE}) {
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

QString ApplicationController::wordsMimeType() const
{
    return QStringLiteral(WORDS_MIME_TYPE);
}

QString ApplicationController::stageMimeType() const
{
    return QStringLiteral(STAGE_MIME_TYPE);
}

QString ApplicationController::sheetsMimeType() const
{
    return QStringLiteral(SHEETS_MIME_TYPE);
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
    if (!m_document->save()) {
        return false;
    }
    RecentFileManager::instance()->addRecent(m_document->url().toLocalFile());
    Q_EMIT windowTitleChanged();
    return true;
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
    RecentFileManager::instance()->addRecent(fileName);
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

bool ApplicationController::exportToPdf(const QUrl &url)
{
    if (!m_document || !url.isLocalFile()) {
        return false;
    }

    std::unique_ptr<KoPrintJob> job;
    if (auto document = qobject_cast<KPrDocument *>(m_document)) {
        job = std::make_unique<KPrPdfPrintJob>(document);
    } else if (auto document = qobject_cast<KWDocument *>(m_document)) {
        // Words prints the shapes of the canvas
        KoCanvasController *controller = KoToolManager::instance()->activeCanvasController();
        if (!controller || !controller->canvas()) {
            return false;
        }
        auto dialog = std::make_unique<KWPrintingDialog>(document, controller->canvas()->shapeManager(), nullptr);
        dialog->printer().setResolution(600);
        dialog->printer().setFullPage(true);
        job = std::move(dialog);
    } else {
        return false;
    }

    QPrinter &printer = job->printer();
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(url.toLocalFile());
    printer.setColorMode(QPrinter::Color);
    printer.setCreator(QStringLiteral("Calligra Gemini"));
    printer.setDocName(m_document->url().fileName());
    if (!job->canPrint()) {
        return false;
    }

    job->setProperty("blocking", true);
    job->setProperty("noprogressdialog", true);
    job->startPrinting(KoPrintJob::DoNotDelete);
    return QFileInfo::exists(url.toLocalFile());
}

QUrl ApplicationController::suggestedFileUrl(const QString &_extension) const
{
    QString extension = _extension;
    if (extension.isEmpty() && m_document) {
        extension = QMimeDatabase().mimeTypeForName(QString::fromLatin1(m_document->nativeFormatMimeType())).preferredSuffix();
    }
    if (m_document && m_document->url().isLocalFile()) {
        const QFileInfo info(m_document->url().toLocalFile());
        return QUrl::fromLocalFile(info.absolutePath() + QLatin1Char('/') + info.completeBaseName() + QLatin1Char('.') + extension);
    }
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString name = i18nc("default file name of a document which was not saved yet", "Untitled");
    return QUrl::fromLocalFile(folder + QLatin1Char('/') + name + QLatin1Char('.') + extension);
}
