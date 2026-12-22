/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "PlaceholderVariableFactory.h"
#include "PlaceholderVariable.h"

#include <KoProperties.h>
#include <KoXmlNS.h>

#include <KLocalizedString>

using namespace Qt::StringLiterals;

PlaceholderVariableFactory::PlaceholderVariableFactory()
    : KoInlineObjectFactoryBase(u"placeholder"_s, TextVariable)
{
    KoInlineObjectTemplate placeholder;
    placeholder.id = u"placeholder"_s;
    placeholder.name = i18nc("@action:inmenu Insert a placeholder field", "Placeholder");
    auto props = new KoProperties();
    props->setProperty("text", i18nc("@info Default text of a placeholder field", "Click to replace"));
    placeholder.properties = props;
    addTemplate(placeholder);

    setOdfElementNames(KoXmlNS::text, {u"placeholder"_s});
}

KoInlineObject *PlaceholderVariableFactory::createInlineObject(const KoProperties *properties) const
{
    auto var = new PlaceholderVariable();
    if (properties) {
        var->readProperties(properties);
    }
    return var;
}
