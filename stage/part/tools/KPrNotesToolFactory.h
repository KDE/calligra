// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <KoToolFactoryBase.h>

class KPrNotesToolFactory : public KoToolFactoryBase
{
public:
    KPrNotesToolFactory();
    KoToolBase *createTool(KoCanvasBase *canvas) override;
};
