/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2007 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2008 Fredy Yanardi <fyanardi@gmail.com>
 * SPDX-FileCopyrightText: 2008 Thorsten Zachmann <zachmann@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoFind.h"
#include "KoFind_p.h"

#include <KActionCollection>
#include <KoCanvasResourceManager.h>
#include <QAction>

class QVariant;

KoFind::KoFind(QWidget *parent, KoCanvasResourceManager *canvasResourceManager, KActionCollection *ac)
    : QObject(parent)
    , d(new KoFindPrivate(this, canvasResourceManager, parent))
{
    connect(canvasResourceManager, &KoCanvasResourceManager::canvasResourceChanged, this, [this](int a, const QVariant &b) {
        d->resourceChanged(a, b);
    });
    ac->addAction(KStandardAction::Find, "edit_find", this, [this] {
        d->findActivated();
    });
    d->findNext = ac->addAction(KStandardAction::FindNext, "edit_findnext", this, [this] {
        d->findNextActivated();
    });
    d->findNext->setEnabled(false);
    d->findPrev = ac->addAction(KStandardAction::FindPrev, "edit_findprevious", this, [this] {
        d->findPreviousActivated();
    });
    d->findPrev->setEnabled(false);
    ac->addAction(KStandardAction::Replace, "edit_replace", this, [this] {
        d->replaceActivated();
    });
}

KoFind::~KoFind()
{
    delete d;
}

#include "moc_KoFind.cpp"
