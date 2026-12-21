/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2010 Thomas Zander <zander@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KWChangePageStyleCommand.h"
#include "../KWDocument.h"
#include "../frames/KWFrameLayout.h"
#include "../frames/KWTextFrameSet.h"

#include <KoParagraphStyle.h>
#include <KoTableStyle.h>
#include <KoTextLayoutRootArea.h>
#include <KoTextShapeData.h>

#include <QTextTable>

#include <limits>

KWChangePageStyleCommand::KWChangePageStyleCommand(KWDocument *document, KWPage &page, const KWPageStyle &newStyle, KUndo2Command *parent)
    : KUndo2Command(kundo2_i18nc("Undo command for applying a style to a page", "Set Page Style"), parent)
    , m_document(document)
    , m_newStyle(newStyle)
    , m_oldStyle(page.pageStyle())
    , m_page(page)
    , m_pageNumber(page.pageNumber())
{
    Q_ASSERT(m_page.isValid());
    if (auto *frames = document->mainFrameSet()) {
        int start = std::numeric_limits<int>::max();
        for (auto *shape : document->frameLayout()->sequencedShapesOn(frames, m_pageNumber)) {
            if (auto *data = qobject_cast<KoTextShapeData *>(shape->userData())) {
                if (auto *area = data->rootArea()) {
                    const int position = area->startPosition();
                    if (position >= 0)
                        start = qMin(start, position);
                }
            }
        }
        if (start < frames->document()->characterCount()) {
            m_pageStart = QTextCursor(frames->document());
            m_pageStart.setPosition(start);
        }
    }
}

void KWChangePageStyleCommand::redo()
{
    KUndo2Command::redo();
    if (m_first && !m_pageStart.isNull()) {
        // The text anchor retains the master page through reflow and ODF saving.
        if (auto *table = m_pageStart.currentTable()) {
            auto format = table->format();
            format.setProperty(KoTableStyle::MasterPageName, m_newStyle.name());
            table->setFormat(format);
        } else {
            auto format = m_pageStart.blockFormat();
            format.setProperty(KoParagraphStyle::MasterPageName, m_newStyle.name());
            m_pageStart.setBlockFormat(format);
        }
    }
    m_first = false;
    apply(m_newStyle);
}

void KWChangePageStyleCommand::undo()
{
    KUndo2Command::undo();
    apply(m_oldStyle);
}

void KWChangePageStyleCommand::apply(const KWPageStyle &style)
{
    if (!m_page.isValid())
        m_page = m_document->pageManager()->page(m_pageNumber);
    if (m_page.isValid()) {
        m_page.setPageStyle(style);
        m_document->updatePagesForStyle(style);
    }
}
