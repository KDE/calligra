/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008 Jan Hambrecht <jaham@gmx.net>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoInputDeviceHandlerRegistry.h"
#include "KoInputDeviceHandler.h"

#include <QGlobalStatic>

#include <KoPluginLoader.h>

Q_GLOBAL_STATIC(KoInputDeviceHandlerRegistry, s_instance)

KoInputDeviceHandlerRegistry::KoInputDeviceHandlerRegistry() = default;

void KoInputDeviceHandlerRegistry::init()
{
    KoPluginLoader::PluginsConfig config;
    config.whiteList = "DevicePlugins";
    config.blacklist = "DevicePluginsDisabled";
    config.group = "calligra";
    KoPluginLoader::load(QStringLiteral("calligra/devices"), config);

    const auto allKeys = keys();
    for (const QString &id : allKeys) {
        KoInputDeviceHandler *d = value(id);
        if (d)
            d->start();
    }
}

KoInputDeviceHandlerRegistry::~KoInputDeviceHandlerRegistry()
{
    const auto allAllKeys = keys();
    for (const QString &id : allAllKeys) {
        KoInputDeviceHandler *d = value(id);
        if (d) {
            d->stop();
        }
    }
    const auto allKeys = keys();
    for (const QString &id : allKeys) {
        get(id)->deleteLater();
    }
    // just leak on exit -- we get into trouble for explicitly
    // deleting stuff from static objects, like registries
    // qDeleteAll(doubleEntries());
}

KoInputDeviceHandlerRegistry *KoInputDeviceHandlerRegistry::instance()
{
    if (!s_instance.exists()) {
        s_instance->init();
    }
    return s_instance;
}
