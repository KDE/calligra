/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2006, 2009 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2012-2014 C. Boemann <cbo@boemann.dk>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "OdfTextTrackStyles.h"
#include "KoCharacterStyle.h"
#include "KoParagraphStyle.h"
#include "KoStyleManager.h"
#include "KoTextDocument.h"
#include "commands/ChangeStylesMacroCommand.h"

#include <QTextDocument>

#include <utility>

QHash<QObject *, OdfTextTrackStyles *> OdfTextTrackStyles::instances;

OdfTextTrackStyles *OdfTextTrackStyles::instance(KoStyleManager *manager)
{
    if (!instances.contains(manager)) {
        instances[manager] = new OdfTextTrackStyles(manager);
        connect(manager, &QObject::destroyed, instances[manager], &OdfTextTrackStyles::styleManagerDied);
    }

    return instances[manager];
}

void OdfTextTrackStyles::registerDocument(QTextDocument *qDoc)
{
    if (!m_documents.contains(qDoc)) {
        m_documents.append(qDoc);
        connect(qDoc, &QObject::destroyed, this, &OdfTextTrackStyles::documentDied);
    }
}

void OdfTextTrackStyles::unregisterDocument(QTextDocument *qDoc)
{
    if (m_documents.contains(qDoc)) {
        m_documents.removeOne(qDoc);
    }
}

OdfTextTrackStyles::OdfTextTrackStyles(KoStyleManager *manager)
    : QObject(manager)
    , m_styleManager(manager)
{
    connect(manager, &KoStyleManager::editHasBegun, this, &OdfTextTrackStyles::beginEdit);
    connect(manager, &KoStyleManager::editHasEnded, this, &OdfTextTrackStyles::endEdit);
    connect(manager,
            &KoStyleManager::characterStyleHasChanged,
            this,
            QOverload<int, const KoCharacterStyle *, const KoCharacterStyle *>::of(&OdfTextTrackStyles::recordStyleChange));
    connect(manager,
            &KoStyleManager::paragraphStyleHasChanged,
            this,
            QOverload<int, const KoParagraphStyle *, const KoParagraphStyle *>::of(&OdfTextTrackStyles::recordStyleChange));
}

OdfTextTrackStyles::~OdfTextTrackStyles() = default;

void OdfTextTrackStyles::beginEdit()
{
    Q_ASSERT(m_changeCommand == nullptr);
    m_changeCommand = std::make_unique<ChangeStylesMacroCommand>(m_documents, m_styleManager.data());
}

void OdfTextTrackStyles::endEdit()
{
    KUndo2Stack *undoStack = m_documents.length() > 0 ? KoTextDocument(m_documents.first()).undoStack() : nullptr;
    if (undoStack) {
        undoStack->push(std::move(m_changeCommand));
    } else {
        m_changeCommand.reset();
    }
}

void OdfTextTrackStyles::recordStyleChange(int id, const KoParagraphStyle *origStyle, const KoParagraphStyle *newStyle)
{
    m_changeCommand->changedStyle(id);

    if (origStyle != newStyle) {
        m_changeCommand->origStyle(origStyle->clone());
        m_changeCommand->changedStyle(newStyle->clone());
    }
}

void OdfTextTrackStyles::recordStyleChange(int id, const KoCharacterStyle *origStyle, const KoCharacterStyle *newStyle)
{
    m_changeCommand->changedStyle(id);

    if (origStyle != newStyle) {
        m_changeCommand->origStyle(origStyle->clone());
        m_changeCommand->changedStyle(newStyle->clone());
    }
}

void OdfTextTrackStyles::styleManagerDied(QObject *manager)
{
    OdfTextTrackStyles::instances.remove(manager);
}

void OdfTextTrackStyles::documentDied(QObject *document)
{
    unregisterDocument(static_cast<QTextDocument *>(document));
}
