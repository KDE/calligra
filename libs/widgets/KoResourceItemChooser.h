/* This file is part of the KDE project
   SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
   SPDX-FileCopyrightText: 2007 Jan Hambrecht <jaham@gmx.net>
   SPDX-FileCopyrightText: 2007 Sven Langkamp <sven.langkamp@gmail.com>
   SPDX-FileCopyrightText: 2010 Boudewijn Rempt <boud@valdyas.org>
   SPDX-FileCopyrightText: 2011 Srikanth Tiyyagura <srikanth.tulasiram@gmail.com>
   SPDX-FileCopyrightText: 2011 José Luis Vergara <pentalis@gmail.com>
   SPDX-FileCopyrightText: 2013 Sascha Suelzer <s.suelzer@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KO_RESOURCE_ITEM_CHOOSER
#define KO_RESOURCE_ITEM_CHOOSER

#include <QWidget>

#include "kowidgets_export.h"

class QModelIndex;
class KoResource;
class KoResourceServerBase;

/**
 * A widget showing the resources of a resource server in a grid, with
 * buttons to import and remove resources.
 */
class KOWIDGETS_EXPORT KoResourceItemChooser : public QWidget
{
    Q_OBJECT
public:
    explicit KoResourceItemChooser(KoResourceServerBase *server, QWidget *parent = nullptr);
    ~KoResourceItemChooser() override;

    /// Sets number of columns in the view
    void setColumnCount(int columnCount);

    /// @returns the selected resource, nullptr if no resource is selected
    KoResource *currentResource() const;

    /// Sets the item representing the resource as selected
    void setCurrentResource(KoResource *resource);

Q_SIGNALS:
    /// Emitted when a resource was selected
    void resourceSelected(KoResource *resource);

private:
    void activated(const QModelIndex &index);
    void importResource();
    void removeResource();
    void updateButtonState();

    class Private;
    Private *const d;
};

#endif // KO_RESOURCE_ITEM_CHOOSER
