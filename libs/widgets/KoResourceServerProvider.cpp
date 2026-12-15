/*  This file is part of the KDE project

    SPDX-FileCopyrightText: 1999 Matthias Elter <elter@kde.org>
    SPDX-FileCopyrightText: 2003 Patrick Julien <freak@codepimps.org>
    SPDX-FileCopyrightText: 2005 Sven Langkamp <sven.langkamp@gmail.com>
    SPDX-FileCopyrightText: 2011 Srikanth Tiyyagura <srikanth.tulasiram@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "KoResourceServerProvider.h"

#include <QDir>
#include <QGlobalStatic>

#include <QStringList>
#include <memory>

#include "KoResourcePaths.h"
#include "KoSegmentGradient.h"
#include "KoStopGradient.h"

class GradientResourceServer : public KoResourceServer<KoAbstractGradient>
{
public:
    GradientResourceServer(const QString &type, const QString &extensions)
        : KoResourceServer<KoAbstractGradient>(type, extensions)
        , m_foregroundToTransparent(nullptr)
        , m_foregroundToBackground(nullptr)
    {
        insertSpecialGradients();
    }

    void insertSpecialGradients()
    {
        QList<KoGradientStop> stops;

        KoStopGradient *gradient = new KoStopGradient("");
        gradient->setType(QGradient::LinearGradient);
        gradient->setName("Foreground to Transparent");
        stops << KoGradientStop(0.0, QColor(Qt::black)) << KoGradientStop(1.0, QColor(0, 0, 0, 0));

        gradient->setStops(stops);
        gradient->setValid(true);
        addResource(gradient, false, true);
        m_foregroundToTransparent = gradient;

        gradient = new KoStopGradient("");
        gradient->setType(QGradient::LinearGradient);
        gradient->setName("Foreground to Background");

        stops.clear();
        stops << KoGradientStop(0.0, QColor(Qt::black)) << KoGradientStop(1.0, QColor(Qt::white));

        gradient->setStops(stops);
        gradient->setValid(true);
        addResource(gradient, false, true);
        m_foregroundToBackground = gradient;
    }

private:
    friend class KoResourceBundle;

    KoAbstractGradient *createResource(const QString &filename) override
    {
        QString fileExtension;
        int index = filename.lastIndexOf('.');

        if (index != -1)
            fileExtension = filename.mid(index).toLower();

        KoAbstractGradient *grad = nullptr;

        if (fileExtension == ".svg" || fileExtension == ".kgr")
            grad = new KoStopGradient(filename);
        else if (fileExtension == ".ggr")
            grad = new KoSegmentGradient(filename);

        return grad;
    }

    QList<KoResource *> sortedResources() const override
    {
        QList<KoResource *> resources = KoResourceServer<KoAbstractGradient>::sortedResources();
        QList<KoResource *> sorted;
        if (m_foregroundToTransparent && resources.contains(m_foregroundToTransparent)) {
            sorted.append(resources.takeAt(resources.indexOf(m_foregroundToTransparent)));
        }
        if (m_foregroundToBackground && resources.contains(m_foregroundToBackground)) {
            sorted.append(resources.takeAt(resources.indexOf(m_foregroundToBackground)));
        }
        return sorted + resources;
    }

    KoResource *m_foregroundToTransparent;
    KoResource *m_foregroundToBackground;
};

struct Q_DECL_HIDDEN KoResourceServerProvider::Private {
    std::unique_ptr<KoResourceServer<KoPattern>> patternServer;
    std::unique_ptr<KoResourceServer<KoAbstractGradient>> gradientServer;
    std::unique_ptr<KoResourceServer<KoColorSet>> paletteServer;
};

KoResourceServerProvider::KoResourceServerProvider()
    : d(new Private)
{
    KoResourcePaths::addResourceType("ko_patterns", "data", "calligra/patterns/");
    KoResourcePaths::addResourceDir("ko_patterns", "/usr/share/create/patterns/gimp");
    KoResourcePaths::addResourceDir("ko_patterns", QDir::homePath() + QString("/.create/patterns/gimp"));

    KoResourcePaths::addResourceType("ko_gradients", "data", "karbon/gradients/");
    KoResourcePaths::addResourceDir("ko_gradients", "/usr/share/create/gradients/gimp");
    KoResourcePaths::addResourceDir("ko_gradients", QDir::homePath() + QString("/.create/gradients/gimp"));

    KoResourcePaths::addResourceType("ko_palettes", "data", "calligra/palettes/");
    KoResourcePaths::addResourceType("ko_palettes", "data", "karbon/palettes/");
    KoResourcePaths::addResourceDir("ko_palettes", "/usr/share/create/swatches");
    KoResourcePaths::addResourceDir("ko_palettes", QDir::homePath() + QString("/.create/swatches"));
}

KoResourceServerProvider::~KoResourceServerProvider()
{
    delete d;
}

Q_GLOBAL_STATIC(KoResourceServerProvider, s_instance);

KoResourceServerProvider *KoResourceServerProvider::instance()
{
    return s_instance;
}

// Creates the server on first use, so resources are only read when needed
template<class Server, class Base>
static Base *ensureServer(std::unique_ptr<Base> &server, const QString &type, const QString &extensions)
{
    if (!server) {
        server = std::make_unique<Server>(type, extensions);
        QDir().mkpath(server->saveLocation());
        server->loadResources();
    }
    return server.get();
}

KoResourceServer<KoPattern> *KoResourceServerProvider::patternServer()
{
    return ensureServer<KoResourceServerSimpleConstruction<KoPattern>>(d->patternServer,
                                                                       QStringLiteral("ko_patterns"),
                                                                       QStringLiteral("*.pat:*.jpg:*.gif:*.png:*.tif:*.xpm:*.bmp"));
}

KoResourceServer<KoAbstractGradient> *KoResourceServerProvider::gradientServer()
{
    return ensureServer<GradientResourceServer>(d->gradientServer, QStringLiteral("ko_gradients"), QStringLiteral("*.kgr:*.svg:*.ggr"));
}

KoResourceServer<KoColorSet> *KoResourceServerProvider::paletteServer()
{
    return ensureServer<KoResourceServerSimpleConstruction<KoColorSet>>(d->paletteServer,
                                                                        QStringLiteral("ko_palettes"),
                                                                        QStringLiteral("*.gpl:*.pal:*.act:*.aco:*.css:*.colors"));
}
