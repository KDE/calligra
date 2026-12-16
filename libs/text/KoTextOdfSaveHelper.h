/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008 Thorsten Zachmann <zachmann@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef KOTEXTODFSAVEHELPER_H
#define KOTEXTODFSAVEHELPER_H

#include "kotext_export.h"
#include <KoDragOdfSaveHelper.h>

class QTextDocument;
class KoStyleManager;

class KOTEXT_EXPORT KoTextOdfSaveHelper : public KoDragOdfSaveHelper
{
public:
    KoTextOdfSaveHelper(const QTextDocument *document, int from, int to);
    ~KoTextOdfSaveHelper() override;

    /// reimplemented
    bool writeBody() override;

    KoShapeSavingContext *context(KoXmlWriter *bodyWriter, KoGenStyles &mainStyles, KoEmbeddedDocumentSaver &embeddedSaver) override;

    KoStyleManager *styleManager() const;

private:
    struct Private;
    Private *const d;
};

#endif /* KOTEXTODFSAVEHELPER_H */
