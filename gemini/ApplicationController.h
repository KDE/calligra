/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>
#include <qqmlregistration.h>

class KoDocument;

/**
 * Glue between the QML user interface and the currently opened Calligra document.
 */
class ApplicationController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStateChanged)
    Q_PROPERTY(QStringList openFileNameFilters READ openFileNameFilters CONSTANT)
    Q_PROPERTY(QString wordsMimeType READ wordsMimeType CONSTANT)
    Q_PROPERTY(QString stageMimeType READ stageMimeType CONSTANT)
    Q_PROPERTY(QString sheetsMimeType READ sheetsMimeType CONSTANT)

public:
    explicit ApplicationController(QObject *parent = nullptr);
    ~ApplicationController() override;

    QString windowTitle() const;
    bool canUndo() const;
    bool canRedo() const;
    QStringList openFileNameFilters() const;
    QString wordsMimeType() const;
    QString stageMimeType() const;
    QString sheetsMimeType() const;

    /// Make the KoDocument loaded by a Calligra.Document the current document
    Q_INVOKABLE void setCurrentDocument(QObject *document);

    /// Whether the current document has unsaved changes
    Q_INVOKABLE bool isDocumentModified() const;

    Q_INVOKABLE QString urlToLocalFile(const QUrl &url) const;

    /// Why @p fileName cannot be opened, or an empty string if it can be tried
    Q_INVOKABLE QString checkFileCanBeOpened(const QString &fileName) const;

    Q_INVOKABLE bool fileExists(const QString &fileName) const;

    /// The native mime type of the application handling @p fileName, or an empty string if none does
    Q_INVOKABLE QString documentClass(const QString &fileName) const;

    /// @p fileName, a local file or a newfile: or template: url, as a url to load
    Q_INVOKABLE QUrl documentUrl(const QString &fileName) const;

    /// Whether the current document can be saved without asking for a file name
    Q_INVOKABLE bool hasFileName() const;

    /// Save the current document to its file
    Q_INVOKABLE bool save();

    /// Save the current document to @p url in its native format
    Q_INVOKABLE bool saveAs(const QUrl &url);

    /// Forget the unsaved changes of the current document
    Q_INVOKABLE void discardChanges();

    /// File dialog filters for saving the current document
    Q_INVOKABLE QStringList saveFileNameFilters() const;

    /// Export the current document to a PDF file at @p url, not supported for spreadsheets
    Q_INVOKABLE bool exportToPdf(const QUrl &url);

    /// Suggested file for @p extension, next to the current document. Without extension, use the native one.
    Q_INVOKABLE QUrl suggestedFileUrl(const QString &extension) const;

public Q_SLOTS:
    void undo();
    void redo();

Q_SIGNALS:
    void windowTitleChanged();
    void undoStateChanged();

private:
    void setDocument(KoDocument *document);

    QPointer<KoDocument> m_document;
};
