/* This file is part of the KDE libraries
   SPDX-FileCopyrightText: 2009 Thomas Zander <zander@kde.org>

   SPDX-License-Identifier: LGPL-2.0-only
*/

#include "KoStandardAction.h"

#include <KActionCollection>
#include <KLocalizedString>
#include <QMetaMethod>
#include <ktoggleaction.h>

QAction *KoStandardAction::create(StandardAction id, QObject *parent)
{
    QAction *newAction = nullptr;

    switch (id) {
    case ShowGuides: {
        KToggleAction *toggle = new KToggleAction(i18n("Show Guides"), parent);
        toggle->setToolTip(i18n("Shows or hides guides"));
        newAction = toggle;
        break;
    }
    case ActionNone:
        return nullptr;
    }

    Q_ASSERT(newAction);
    newAction->setObjectName(name(id));

    KActionCollection *collection = qobject_cast<KActionCollection *>(parent);
    if (collection)
        collection->addAction(newAction->objectName(), newAction);

    return newAction;
}

QAction *KoStandardAction::create(StandardAction id, const QObject *receiver, const char *slot, QObject *parent)
{
    QAction *action = create(id, parent);
    if (action && receiver && slot && (slot[0] == '1' || slot[0] == '2')) {
        const auto *metaObject = receiver->metaObject();
        const int memberIndex = metaObject->indexOfMethod(QMetaObject::normalizedSignature(slot + 1));
        if (memberIndex >= 0) {
            QObject::connect(action, QMetaMethod::fromSignal(&QAction::triggered), receiver, metaObject->method(memberIndex));
        }
    }
    return action;
}

const char *KoStandardAction::name(StandardAction id)
{
    switch (id) {
    case ShowGuides:
        return "view_show_guides";
    default:
        return nullptr;
    };
}

KToggleAction *KoStandardAction::showGuides(QObject *parent)
{
    return static_cast<KToggleAction *>(create(ShowGuides, parent));
}

KToggleAction *KoStandardAction::showGuides(const QObject *receiver, const char *slot, QObject *parent)
{
    return static_cast<KToggleAction *>(create(ShowGuides, receiver, slot, parent));
}
