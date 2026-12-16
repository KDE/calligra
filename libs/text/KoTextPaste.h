/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008 Thorsten Zachmann <zachmann@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef KOTEXTPASTE_H
#define KOTEXTPASTE_H

#include "kotext_export.h"
#include <KoOdfPaste.h>

class KoTextEditor;
class KoShapeController;
class KUndo2Command;
class KoCanvasBase;

class KOTEXT_EXPORT KoTextPaste : public KoOdfPaste
{
public:
    /**
     * @param editor the KoTextEditor the text will be read into
     * @param shapeController the shapecontroller that gives access to the document's shapes and resourcemanager
     */
    KoTextPaste(KoTextEditor *editor, KoShapeController *shapeController, KoCanvasBase *canvas, KUndo2Command *cmd);
    ~KoTextPaste() override;

protected:
    /// reimplemented
    bool process(const KoXmlElement &body, KoOdfReadStore &odfStore) override;

    class Private;
    Private *const d;
};

#endif /* KOTEXTPASTE_H */
