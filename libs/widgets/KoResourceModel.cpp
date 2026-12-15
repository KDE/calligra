/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008-2009 Jan Hambrecht <jaham@gmx.net>
 * SPDX-FileCopyrightText: 2013 Sascha Suelzer <s.suelzer@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoResourceModel.h"

#include "KoResourceServer.h"

#include <KLocalizedString>

#include <cmath>

KoResourceModel::KoResourceModel(KoResourceServerBase *server, QObject *parent)
    : QAbstractTableModel(parent)
    , m_server(server)
    , m_columnCount(4)
{
    Q_ASSERT(m_server);
    connect(m_server, &KoResourceServerBase::resourceAdded, this, &KoResourceModel::resourceAdded);
    connect(m_server, &KoResourceServerBase::removingResource, this, &KoResourceModel::resourceRemoved);
    connect(m_server, &KoResourceServerBase::resourceChanged, this, &KoResourceModel::resourceChanged);
}

KoResourceModel::~KoResourceModel() = default;

KoResourceServerBase *KoResourceModel::server() const
{
    return m_server;
}

QList<KoResource *> KoResourceModel::resources() const
{
    return m_server ? m_server->resourceList() : QList<KoResource *>();
}

int KoResourceModel::rowCount(const QModelIndex & /*parent*/) const
{
    int resourceCount = resources().count();
    if (!resourceCount)
        return 0;

    return static_cast<int>(std::ceil(static_cast<qreal>(resourceCount) / m_columnCount));
}

int KoResourceModel::columnCount(const QModelIndex &) const
{
    return m_columnCount;
}

QVariant KoResourceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    switch (role) {
    case Qt::DisplayRole: {
        KoResource *resource = static_cast<KoResource *>(index.internalPointer());
        if (!resource)
            return QVariant();
        return QVariant(i18n(resource->name().toUtf8().data()));
    }
    case Qt::DecorationRole: {
        KoResource *resource = static_cast<KoResource *>(index.internalPointer());
        if (!resource)
            return QVariant();

        return QVariant(resource->image());
    }
    case KoResourceModel::LargeThumbnailRole: {
        KoResource *resource = static_cast<KoResource *>(index.internalPointer());
        if (!resource)
            return QVariant();

        QSize imageSize = resource->image().size();
        QSize thumbSize(100, 100);
        if (imageSize.height() > thumbSize.height() || imageSize.width() > thumbSize.width()) {
            qreal scaleW = static_cast<qreal>(thumbSize.width()) / static_cast<qreal>(imageSize.width());
            qreal scaleH = static_cast<qreal>(thumbSize.height()) / static_cast<qreal>(imageSize.height());

            qreal scale = qMin(scaleW, scaleH);

            int thumbW = static_cast<int>(imageSize.width() * scale);
            int thumbH = static_cast<int>(imageSize.height() * scale);

            return QVariant(resource->image().scaled(thumbW, thumbH, Qt::IgnoreAspectRatio));
        } else
            return QVariant(resource->image());
    }

    default:
        return QVariant();
    }
}

QModelIndex KoResourceModel::index(int row, int column, const QModelIndex &) const
{
    int index = row * m_columnCount + column;
    const QList<KoResource *> list = resources();
    if (index >= list.count() || index < 0)
        return QModelIndex();

    return createIndex(row, column, list[index]);
}

void KoResourceModel::doSafeLayoutReset(KoResource *activateAfterReformat)
{
    Q_EMIT beforeResourcesLayoutReset(activateAfterReformat);
    beginResetModel();
    endResetModel();
    Q_EMIT afterResourcesLayoutReset();
}

void KoResourceModel::setColumnCount(int columnCount)
{
    if (columnCount != m_columnCount) {
        Q_EMIT beforeResourcesLayoutReset(nullptr);
        beginResetModel();
        m_columnCount = columnCount;
        endResetModel();
        Q_EMIT afterResourcesLayoutReset();
    }
}

void KoResourceModel::resourceAdded(KoResource *resource)
{
    int newIndex = resources().indexOf(resource);
    if (newIndex >= 0) {
        doSafeLayoutReset(nullptr);
    }
}

void KoResourceModel::resourceRemoved(KoResource *resource)
{
    const QList<KoResource *> remaining = resources();
    KoResource *first = !remaining.isEmpty() && remaining.first() != resource ? remaining.first() : nullptr;
    doSafeLayoutReset(first);
}

void KoResourceModel::resourceChanged(KoResource *resource)
{
    int resourceIndex = resources().indexOf(resource);
    int row = resourceIndex / columnCount();
    int column = resourceIndex % columnCount();

    QModelIndex modelIndex = index(row, column);
    if (!modelIndex.isValid()) {
        return;
    }

    Q_EMIT dataChanged(modelIndex, modelIndex);
}

QModelIndex KoResourceModel::indexFromResource(KoResource *resource) const
{
    int resourceIndex = resources().indexOf(resource);
    if (columnCount() > 0) {
        int row = resourceIndex / columnCount();
        int column = resourceIndex % columnCount();
        return index(row, column);
    }
    return QModelIndex();
}
