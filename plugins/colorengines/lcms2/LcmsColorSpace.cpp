/*
 *  SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
 *  SPDX-FileCopyrightText: 2005-2006 C. Boemann <cbo@boemann.dk>
 *  SPDX-FileCopyrightText: 2004, 2006-2007 Cyrille Berger <cberger@cberger.net>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "LcmsColorSpace.h"
#include "KoColorConversionTransformationFactory.h"
#include "KoColorModelStandardIds.h"

#include <QDebug>
#include <QHash>
#include <QMutex>

std::shared_ptr<KoLcmsDefaultTransformations>
KoLcmsDefaultTransformations::get(const QString &id, LcmsColorProfileContainer *profile, cmsUInt32Number colorSpaceType)
{
    static const std::unique_ptr<void, decltype(&cmsCloseProfile)> rgbProfile(cmsCreate_sRGBProfile(), cmsCloseProfile);
    static QMutex mutex;
    static QHash<QString, QHash<LcmsColorProfileContainer *, std::weak_ptr<KoLcmsDefaultTransformations>>> cache;

    QMutexLocker lock(&mutex);
    auto &transforms = cache[id];
    if (auto existing = transforms.value(profile).lock()) {
        return existing;
    }

    transforms.removeIf([](const std::pair<LcmsColorProfileContainer *const &, std::weak_ptr<KoLcmsDefaultTransformations> &> &entry) {
        return entry.second.expired();
    });

    const auto intent = KoColorConversionTransformation::internalRenderingIntent();
    const auto flags = KoColorConversionTransformation::internalConversionFlags();
    auto result = std::make_shared<KoLcmsDefaultTransformations>();
    result->fromRGB.reset(cmsCreateTransform(rgbProfile.get(), TYPE_BGR_8, profile->lcmsProfile(), colorSpaceType, intent, flags));
    result->toRGB.reset(cmsCreateTransform(profile->lcmsProfile(), colorSpaceType, rgbProfile.get(), TYPE_BGR_8, intent, flags));
    Q_ASSERT(result->fromRGB && result->toRGB);
    transforms.insert(profile, result);
    return result;
}

// -- LcmsColorSpaceFactory --
QList<KoColorConversionTransformationFactory *> LcmsColorSpaceFactory::colorConversionLinks() const
{
    return QList<KoColorConversionTransformationFactory *>();
}

KoColorProfile *LcmsColorSpaceFactory::createColorProfile(const QByteArray &rawData) const
{
    return new IccColorProfile(rawData);
}
