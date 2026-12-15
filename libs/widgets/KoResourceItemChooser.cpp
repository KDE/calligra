/* This file is part of the KDE project
   SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
   SPDX-FileCopyrightText: 2007 Jan Hambrecht <jaham@gmx.net>
   SPDX-FileCopyrightText: 2007 Sven Langkamp <sven.langkamp@gmail.com>
   SPDX-FileCopyrightText: 2011 Srikanth Tiyyagura <srikanth.tulasiram@gmail.com>
   SPDX-FileCopyrightText: 2011 José Luis Vergara <pentalis@gmail.com>
   SPDX-FileCopyrightText: 2013 Sascha Suelzer <s.suelzer@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "KoResourceItemChooser.h"

#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

#include <KLocalizedString>
#include <KoFileDialog.h>
#include <KoIcon.h>

#include "KoResource.h"
#include "KoResourceItemDelegate.h"
#include "KoResourceItemView.h"
#include "KoResourceModel.h"
#include "KoResourceServer.h"

class Q_DECL_HIDDEN KoResourceItemChooser::Private
{
public:
    KoResourceServerBase *server = nullptr;
    KoResourceModel *model = nullptr;
    KoResourceItemView *view = nullptr;
    QPushButton *removeButton = nullptr;
    bool updatesBlocked = false;
    KoResource *savedResourceWhileReset = nullptr;
};

KoResourceItemChooser::KoResourceItemChooser(KoResourceServerBase *server, QWidget *parent)
    : QWidget(parent)
    , d(new Private())
{
    Q_ASSERT(server);
    d->server = server;

    d->model = new KoResourceModel(server, this);
    connect(d->model, &KoResourceModel::beforeResourcesLayoutReset, this, [this](KoResource *activateAfterReset) {
        d->savedResourceWhileReset = activateAfterReset ? activateAfterReset : currentResource();
    });
    connect(d->model, &KoResourceModel::afterResourcesLayoutReset, this, [this]() {
        if (d->savedResourceWhileReset) {
            const QSignalBlocker blocker(this);
            setCurrentResource(d->savedResourceWhileReset);
        }
    });

    d->view = new KoResourceItemView(this);
    d->view->setModel(d->model);
    d->view->setItemDelegate(new KoResourceItemDelegate(this));
    d->view->setSelectionMode(QAbstractItemView::SingleSelection);
    d->view->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);
    connect(d->view, &KoResourceItemView::currentResourceChanged, this, &KoResourceItemChooser::activated);

    auto importButton = new QPushButton(this);
    importButton->setIcon(koIcon("document-open"));
    importButton->setToolTip(i18nc("@info:tooltip", "Import resource"));
    connect(importButton, &QPushButton::clicked, this, &KoResourceItemChooser::importResource);

    d->removeButton = new QPushButton(this);
    d->removeButton->setIcon(koIcon("trash-empty"));
    d->removeButton->setToolTip(i18nc("@info:tooltip", "Delete resource"));
    connect(d->removeButton, &QPushButton::clicked, this, &KoResourceItemChooser::removeResource);

    auto buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(0);
    buttonLayout->setContentsMargins({});
    buttonLayout->addWidget(importButton);
    buttonLayout->addWidget(d->removeButton);
    buttonLayout->addStretch(2);

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    layout->addWidget(d->view);
    layout->addLayout(buttonLayout);

    updateButtonState();
    activated(d->model->index(0, 0));
}

KoResourceItemChooser::~KoResourceItemChooser()
{
    disconnect();
    delete d;
}

void KoResourceItemChooser::importResource()
{
    KoFileDialog dialog(nullptr, KoFileDialog::OpenFile, QStringLiteral("OpenDocument"));
    dialog.setNameFilter(d->server->extensions().replace(QLatin1Char(':'), QLatin1Char(' ')));
    dialog.setCaption(i18nc("@title:window", "Choose File to Add"));
    const QString filename = dialog.filename();
    if (!filename.isEmpty()) {
        d->server->importResourceFile(filename);
    }
    updateButtonState();
}

void KoResourceItemChooser::removeResource()
{
    const QModelIndex index = d->view->currentIndex();
    KoResource *resource = index.isValid() ? static_cast<KoResource *>(index.internalPointer()) : nullptr;
    if (!resource) {
        return;
    }

    // select the previous item once this one is gone
    const int row = index.column() == 0 ? qMax(0, index.row() - 1) : index.row();
    const int column = qMax(0, index.column() - 1);

    d->server->removeResourceAndBlacklist(resource);

    const QModelIndex newIndex = d->model->index(row, column);
    if (newIndex.isValid()) {
        d->view->setCurrentIndex(newIndex);
    }
    activated(newIndex);
    updateButtonState();
}

void KoResourceItemChooser::setColumnCount(int columnCount)
{
    d->model->setColumnCount(columnCount);
}

KoResource *KoResourceItemChooser::currentResource() const
{
    const QModelIndex index = d->view->currentIndex();
    return index.isValid() ? static_cast<KoResource *>(index.internalPointer()) : nullptr;
}

void KoResourceItemChooser::setCurrentResource(KoResource *resource)
{
    // don't update if the change came from the same chooser
    if (d->updatesBlocked) {
        return;
    }

    const QModelIndex index = d->model->indexFromResource(resource);
    if (index.isValid()) {
        d->view->setCurrentIndex(index);
    }
}

void KoResourceItemChooser::activated(const QModelIndex &)
{
    KoResource *resource = currentResource();
    if (resource) {
        d->updatesBlocked = true;
        Q_EMIT resourceSelected(resource);
        d->updatesBlocked = false;
    }
    updateButtonState();
}

void KoResourceItemChooser::updateButtonState()
{
    d->removeButton->setEnabled(currentResource() != nullptr);
}
