/*  This file is part of the KDE project

    SPDX-FileCopyrightText: 1999 Matthias Elter <elter@kde.org>
    SPDX-FileCopyrightText: 2003 Patrick Julien <freak@codepimps.org>
    SPDX-FileCopyrightText: 2005 Sven Langkamp <sven.langkamp@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-or-later
 */

#ifndef KORESOURCESERVERPROVIDER_H
#define KORESOURCESERVERPROVIDER_H

#include <kowidgets_export.h>

#include "KoAbstractGradient.h"
#include "KoColorSet.h"
#include "KoPattern.h"
#include "KoResourceServer.h"

class KOWIDGETS_EXPORT KoResourceServerProvider : public QObject
{
    Q_OBJECT

public:
    KoResourceServerProvider();
    ~KoResourceServerProvider() override;

    static KoResourceServerProvider *instance();

    KoResourceServer<KoPattern> *patternServer();
    KoResourceServer<KoAbstractGradient> *gradientServer();
    KoResourceServer<KoColorSet> *paletteServer();

private:
    KoResourceServerProvider(const KoResourceServerProvider &);
    KoResourceServerProvider operator=(const KoResourceServerProvider &);

private:
    struct Private;
    Private *const d;
};

#endif // KORESOURCESERVERPROVIDER_H
