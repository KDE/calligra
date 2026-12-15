/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008 Jan Hambrecht <jaham@gmx.net>
 * SPDX-FileCopyrightText: 2013 Sascha Suelzer <s.suelzer@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef KORESOURCEMODEL_H
#define KORESOURCEMODEL_H

#include <QAbstractTableModel>
#include <QPointer>

#include "kowidgets_export.h"

class KoResource;
class KoResourceServerBase;

/// Table model showing the resources of a resource server
class KOWIDGETS_EXPORT KoResourceModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit KoResourceModel(KoResourceServerBase *server, QObject *parent = nullptr);
    ~KoResourceModel() override;

    /// reimplemented
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /// reimplemented
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    /// reimplemented
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    /// reimplemented
    QModelIndex index(int row, int column = 0, const QModelIndex &parent = QModelIndex()) const override;

    /// Sets the number of columns to display
    void setColumnCount(int columnCount);

    /// Extensions to Qt::ItemDataRole.
    enum ItemDataRole {
        /// A larger thumbnail for displaying in a tooltip. 200x200 or so.
        LargeThumbnailRole = 33
    };

    QModelIndex indexFromResource(KoResource *resource) const;

    KoResourceServerBase *server() const;
    QList<KoResource *> resources() const;

Q_SIGNALS:
    void beforeResourcesLayoutReset(KoResource *activateAfterReformat);
    void afterResourcesLayoutReset();

private:
    void doSafeLayoutReset(KoResource *activateAfterReformat);
    void resourceAdded(KoResource *resource);
    void resourceRemoved(KoResource *resource);
    void resourceChanged(KoResource *resource);

    QPointer<KoResourceServerBase> m_server;
    int m_columnCount;
};

#endif // KORESOURCEMODEL_H
