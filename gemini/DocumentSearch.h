/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <qqmlregistration.h>

class KoDocument;
class KoFindMatch;
class KoFindText;

/**
 * Searches the text of a Words or Stage document and shows the matches.
 */
class DocumentSearch : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject *document READ document WRITE setDocument NOTIFY documentChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(bool caseSensitive READ caseSensitive WRITE setCaseSensitive NOTIFY caseSensitiveChanged)
    Q_PROPERTY(int matchCount READ matchCount NOTIFY matchesChanged)
    /// Position of the current match, starting at 1, or 0 without matches
    Q_PROPERTY(int currentMatch READ currentMatch NOTIFY matchesChanged)

public:
    explicit DocumentSearch(QObject *parent = nullptr);
    ~DocumentSearch() override;

    QObject *document() const;
    void setDocument(QObject *document);

    QString text() const;
    void setText(const QString &text);

    bool caseSensitive() const;
    void setCaseSensitive(bool caseSensitive);

    int matchCount() const;
    int currentMatch() const;

    Q_INVOKABLE void findNext();
    Q_INVOKABLE void findPrevious();

    /// Remove the highlighting of the matches
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void documentChanged();
    void textChanged();
    void caseSensitiveChanged();
    void matchesChanged();
    /// The current match is on another slide, with @p index starting at 0
    void slideRequested(int index);

private:
    void find();
    void updateTexts();
    void showMatch(const KoFindMatch &match);
    void updateCanvas();

    QPointer<KoDocument> m_document;
    KoFindText *m_find;
    QString m_text;
};
