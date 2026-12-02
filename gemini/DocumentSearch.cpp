/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "DocumentSearch.h"

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>

#include <KWDocument.h>
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoCanvasResourceManager.h>
#include <KoFindMatch.h>
#include <KoFindOption.h>
#include <KoFindOptionSet.h>
#include <KoFindText.h>
#include <KoPADocument.h>
#include <KoPAPageBase.h>
#include <KoShape.h>
#include <KoText.h>
#include <KoTextDocumentLayout.h>
#include <KoTextLayoutRootArea.h>
#include <KoTextShapeData.h>
#include <KoToolManager.h>
#include <frames/KWTextFrameSet.h>

namespace
{
KoCanvasBase *activeCanvas()
{
    KoCanvasController *controller = KoToolManager::instance()->activeCanvasController();
    return controller ? controller->canvas() : nullptr;
}
}

DocumentSearch::DocumentSearch(QObject *parent)
    : QObject(parent)
    , m_find(new KoFindText(this))
{
    connect(m_find, &KoFindBase::matchFound, this, &DocumentSearch::showMatch);
    connect(m_find, &KoFindBase::updateCanvas, this, &DocumentSearch::updateCanvas);
    connect(m_find, &KoFindBase::hasMatchesChanged, this, &DocumentSearch::matchesChanged);
}

DocumentSearch::~DocumentSearch()
{
    clear();
}

QObject *DocumentSearch::document() const
{
    return m_document;
}

void DocumentSearch::setDocument(QObject *document)
{
    auto koDocument = qobject_cast<KoDocument *>(document);
    if (m_document == koDocument) {
        return;
    }
    if (m_document) {
        disconnect(m_document, nullptr, this, nullptr);
    }
    m_document = koDocument;
    if (auto wordsDocument = qobject_cast<KWDocument *>(m_document)) {
        // Shapes with text can be added and removed while editing
        connect(wordsDocument, &KWDocument::shapeAdded, this, &DocumentSearch::updateTexts);
        connect(wordsDocument, &KWDocument::shapeRemoved, this, &DocumentSearch::updateTexts);
    }
    updateTexts();
    Q_EMIT documentChanged();
}

QString DocumentSearch::text() const
{
    return m_text;
}

void DocumentSearch::setText(const QString &text)
{
    if (m_text == text) {
        return;
    }
    m_text = text;
    find();
    Q_EMIT textChanged();
}

bool DocumentSearch::caseSensitive() const
{
    return m_find->options()->option(QStringLiteral("caseSensitive"))->value().toBool();
}

void DocumentSearch::setCaseSensitive(bool caseSensitive)
{
    if (caseSensitive == this->caseSensitive()) {
        return;
    }
    m_find->options()->setOptionValue(QStringLiteral("caseSensitive"), caseSensitive);
    find();
    Q_EMIT caseSensitiveChanged();
}

int DocumentSearch::matchCount() const
{
    return int(m_find->matches().count());
}

int DocumentSearch::currentMatch() const
{
    const KoFindMatch current = m_find->currentMatch();
    if (!current.isValid()) {
        return 0;
    }
    return int(m_find->matches().indexOf(current)) + 1;
}

void DocumentSearch::find()
{
    if (m_text.isEmpty()) {
        clear();
        return;
    }
    // Search from the start, not from the text cursor
    m_find->options()->setOptionValue(QStringLiteral("fromCursor"), false);
    m_find->find(m_text);
    Q_EMIT matchesChanged();
}

void DocumentSearch::findNext()
{
    if (m_find->hasMatches()) {
        m_find->findNext();
        Q_EMIT matchesChanged();
    }
}

void DocumentSearch::findPrevious()
{
    if (m_find->hasMatches()) {
        m_find->findPrevious();
        Q_EMIT matchesChanged();
    }
}

void DocumentSearch::clear()
{
    m_find->finished();
    Q_EMIT matchesChanged();
}

void DocumentSearch::updateTexts()
{
    QList<QTextDocument *> texts;
    if (auto wordsDocument = qobject_cast<KWDocument *>(m_document)) {
        for (KWFrameSet *frameSet : wordsDocument->frameSets()) {
            if (auto textFrameSet = dynamic_cast<KWTextFrameSet *>(frameSet)) {
                texts.append(textFrameSet->document());
            }
        }
    } else if (auto paDocument = qobject_cast<KoPADocument *>(m_document)) {
        for (KoPAPageBase *page : paDocument->pages()) {
            KoFindText::findTextInShapes(page->shapes(), texts);
        }
    }
    m_find->setDocuments(texts);
    if (!m_text.isEmpty()) {
        find();
    }
}

void DocumentSearch::showMatch(const KoFindMatch &match)
{
    if (!match.isValid() || !match.location().canConvert<QTextCursor>() || !match.container().canConvert<QTextDocument *>()) {
        return;
    }

    const QTextCursor cursor = match.location().value<QTextCursor>();
    QTextDocument *document = match.container().value<QTextDocument *>();
    auto layout = qobject_cast<KoTextDocumentLayout *>(document->documentLayout());
    KoTextLayoutRootArea *area = layout ? layout->rootAreaForPosition(cursor.selectionStart()) : nullptr;
    KoShape *shape = area ? area->associatedShape() : nullptr;
    if (!shape) {
        return;
    }

    if (auto paDocument = qobject_cast<KoPADocument *>(m_document)) {
        if (KoPAPageBase *page = paDocument->pageByShape(shape)) {
            Q_EMIT slideRequested(paDocument->pageIndex(page));
        }
    }

    KoCanvasBase *canvas = activeCanvas();
    if (!canvas) {
        return;
    }

    // Let the text tool select the match when editing
    canvas->resourceManager()->setResource(KoText::CurrentTextAnchor, cursor.anchor());
    canvas->resourceManager()->setResource(KoText::CurrentTextPosition, cursor.position());

    // Scroll to the line of the match
    const QTextBlock block = document->findBlock(cursor.selectionStart());
    const QTextLayout *blockLayout = block.layout();
    const QTextLine line = blockLayout ? blockLayout->lineForTextPosition(cursor.selectionStart() - block.position()) : QTextLine();
    auto shapeData = dynamic_cast<KoTextShapeData *>(shape->userData());
    if (!line.isValid() || !shapeData) {
        return;
    }
    QRectF rect(blockLayout->position() + line.rect().topLeft(), line.rect().size());
    rect.translate(0, -shapeData->documentOffset());
    canvas->ensureVisible(shape->absoluteTransformation(nullptr).mapRect(rect));
}

void DocumentSearch::updateCanvas()
{
    if (KoCanvasBase *canvas = activeCanvas()) {
        // The highlights can be anywhere in the document
        canvas->updateCanvas(QRectF(-1e6, -1e6, 2e6, 2e6));
    }
}
