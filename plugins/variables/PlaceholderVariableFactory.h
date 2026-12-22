/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <KoInlineObjectFactoryBase.h>

class PlaceholderVariableFactory : public KoInlineObjectFactoryBase
{
public:
    PlaceholderVariableFactory();

    KoInlineObject *createInlineObject(const KoProperties *properties = nullptr) const override;
};
