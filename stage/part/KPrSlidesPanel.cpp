/*
 * SPDX-FileCopyrightText: 2010 Jean-Nicolas Artaud <jeannicolasartaud@gmail.com>
 * SPDX-FileCopyrightText: 2011 Paul Mendez <paulestebanms@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KPrSlidesPanel.h"

#include "KPrCustomSlideShowsModel.h"
#include "KPrDocument.h"
#include "KPrSlidesManagerView.h"
#include "KPrSlidesSorterDocumentModel.h"
#include "KPrSlidesSorterItemDelegate.h"
#include "KPrView.h"
#include <KoCopyController.h>
#include <KoCutController.h>
#include <KoIcon.h>
#include <KoPACanvasBase.h>
#include <KoPAPageBase.h>
#include <KoToolProxy.h>
#include <KoViewItemContextBar.h>

#include <KLocalizedString>
#include <KMessageBox>

#include <QComboBox>
#include <QLineEdit>
#include <QMenu>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

KPrSlidesPanel::KPrSlidesPanel(KPrView *view, QWidget *parent)
    : QWidget(parent)
    , m_view(view)
    , m_slideList(new KPrSlidesManagerView(this))
    , m_customSlideList(new KPrSlidesManagerView(this))
    , m_slideModel(new KPrSlidesSorterDocumentModel(this, this, view->kprDocument()))
    , m_customShowModel(new KPrCustomSlideShowsModel(view->kprDocument(), this))
    , m_splitter(new QSplitter(Qt::Vertical, this))
    , m_customShowControls(new QWidget(this))
    , m_customShowList(new QComboBox(m_customShowControls))
{
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    layout->addWidget(m_splitter, 1);
    m_splitter->addWidget(m_slideList);
    m_splitter->addWidget(m_customSlideList);
    m_splitter->setChildrenCollapsible(false);
    m_customSlideList->hide();

    m_slideList->setModel(m_slideModel);
    m_slideList->setAccessibleName(i18nc("@label", "Slides"));
    m_slideList->setItemDelegate(new KPrSlidesSorterItemDelegate(m_slideList));
    m_customSlideList->setModel(m_customShowModel);
    m_customSlideList->setAccessibleName(i18nc("@label", "Slides in the Custom Slide Show"));
    m_customSlideList->setItemDelegate(new KPrSlidesSorterItemDelegate(m_customSlideList));
    for (auto *list : {m_slideList, m_customSlideList}) {
        list->setProperty("_breeze_borders_sides", QVariant::fromValue(QFlags{Qt::BottomEdge}));
        list->setSelectionMode(QAbstractItemView::ExtendedSelection);
        list->setDragDropMode(QAbstractItemView::DragDrop);
        list->setEditTriggers(QAbstractItemView::EditKeyPressed);
        connect(list, &KPrSlidesManagerView::zoomIn, this, [this] {
            m_thumbnailWidth = qMin(360, m_thumbnailWidth + 24);
            updateThumbnailSize();
        });
        connect(list, &KPrSlidesManagerView::zoomOut, this, [this] {
            m_thumbnailWidth = qMax(96, m_thumbnailWidth - 24);
            updateThumbnailSize();
        });
        connect(list->selectionModel(), &QItemSelectionModel::selectionChanged, this, &KPrSlidesPanel::updateActions);
        connect(list, &KPrSlidesManagerView::focusChanged, this, &KPrSlidesPanel::updateActions);
    }

    auto addButton = [](QHBoxLayout *layout, const QString &icon, const QString &label) {
        auto button = new QToolButton;
        button->setIcon(QIcon::fromTheme(icon));
        button->setToolTip(label);
        button->setAccessibleName(label);
        layout->addWidget(button);
        return button;
    };

    auto customLayout = new QVBoxLayout(m_customShowControls);
    customLayout->setContentsMargins(4, 4, 4, 4);
    customLayout->setSpacing(4);
    m_customShowList->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_customShowList->setInsertPolicy(QComboBox::NoInsert);
    m_customShowList->setAccessibleName(i18nc("@label:listbox", "Custom slide show"));
    customLayout->addWidget(m_customShowList);
    auto customButtons = new QHBoxLayout;
    customLayout->addLayout(customButtons);
    auto addCustomShow = addButton(customButtons, QStringLiteral("list-add"), i18nc("@action:button", "New Custom Slide Show"));
    m_removeCustomShow = addButton(customButtons, QStringLiteral("list-remove"), i18nc("@action:button", "Delete Custom Slide Show"));
    customButtons->addStretch();
    m_addToCustomShow = addButton(customButtons, QStringLiteral("arrow-down"), i18nc("@action:button", "Add Selected Slides to Custom Show"));
    m_removeFromCustomShow = addButton(customButtons, QStringLiteral("arrow-up"), i18nc("@action:button", "Remove Selected Slides from Custom Show"));
    layout->addWidget(m_customShowControls);
    m_customShowControls->hide();

    auto buttons = new QHBoxLayout;
    buttons->setContentsMargins(4, 4, 4, 4);
    buttons->setSpacing(4);
    auto addSlide = addButton(buttons, QStringLiteral("list-add"), i18nc("@action:button", "Add Slide"));
    m_removeSlide = addButton(buttons, QStringLiteral("list-remove"), i18nc("@action:button", "Delete Selected Slides"));
    buttons->addStretch();
    m_moveUp = addButton(buttons, QStringLiteral("arrow-up"), i18nc("@action:button", "Move Selected Slides Up"));
    m_moveDown = addButton(buttons, QStringLiteral("arrow-down"), i18nc("@action:button", "Move Selected Slides Down"));
    auto more = addButton(buttons, QStringLiteral("overflow-menu"), i18nc("@action:button", "More Slide Actions"));
    auto moreMenu = new QMenu(more);
    more->setMenu(moreMenu);
    more->setPopupMode(QToolButton::InstantPopup);
    layout->addLayout(buttons);

    connect(addSlide, &QToolButton::clicked, m_slideModel, &KPrSlidesSorterDocumentModel::addNewSlide);
    connect(m_removeSlide, &QToolButton::clicked, this, &KPrSlidesPanel::deleteSlides);
    connect(m_moveUp, &QToolButton::clicked, this, [this] {
        moveSlides(-1);
    });
    connect(m_moveDown, &QToolButton::clicked, this, [this] {
        moveSlides(1);
    });
    connect(moreMenu, &QMenu::aboutToShow, this, [this, moreMenu] {
        moreMenu->clear();
        populateSlideMenu(moreMenu, m_slideList->currentIndex());
    });

    connect(addCustomShow, &QToolButton::clicked, this, &KPrSlidesPanel::addCustomSlideShow);
    connect(m_removeCustomShow, &QToolButton::clicked, this, &KPrSlidesPanel::removeCustomSlideShow);
    connect(m_addToCustomShow, &QToolButton::clicked, this, &KPrSlidesPanel::addSlidesToCustomShow);
    connect(m_removeFromCustomShow, &QToolButton::clicked, this, &KPrSlidesPanel::deleteSlidesFromCustomShow);
    connect(m_customShowList, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_view->kprDocument()->setActiveCustomSlideShow(index > 0 ? m_customShowList->itemText(index) : QString());
    });
    connect(view->kprDocument(), &KPrDocument::activeCustomSlideShowChanged, this, &KPrSlidesPanel::setCustomSlideShow);
    connect(m_customShowModel, &KPrCustomSlideShowsModel::customSlideShowsChanged, this, [this] {
        m_view->kprDocument()->setActiveCustomSlideShow(m_customShowModel->activeCustomSlideShow());
        updateCustomSlideShowsList();
    });
    connect(m_customShowModel, &KPrCustomSlideShowsModel::selectPages, this, &KPrSlidesPanel::selectCustomShowPages);

    connect(m_slideList, &QListView::pressed, this, &KPrSlidesPanel::activateSlide);
    connect(m_slideList->selectionModel(), &QItemSelectionModel::currentChanged, this, &KPrSlidesPanel::activateSlide);
    connect(view->proxyObject, &KoPAViewProxyObject::activePageChanged, this, &KPrSlidesPanel::updateActiveSlide);
    connect(m_slideList, &KPrSlidesManagerView::requestContextMenu, this, &KPrSlidesPanel::showSlideMenu);
    connect(m_customSlideList, &KPrSlidesManagerView::requestContextMenu, this, &KPrSlidesPanel::showCustomSlideMenu);
    connect(view->copyController(), &KoCopyController::copyRequested, this, [this] {
        if (m_slideList->hasFocus()) {
            copySlides();
        }
    });
    connect(view->cutController(), &KoCutController::copyRequested, this, [this] {
        if (m_slideList->hasFocus()) {
            cutSlides();
        }
    });

    m_contextBar = new KoViewItemContextBar(m_slideList);
    auto duplicate = m_contextBar->addContextButton(i18nc("@action:button", "Duplicate Slide"), QStringLiteral("edit-copy"));
    auto remove = m_contextBar->addContextButton(i18nc("@action:button", "Delete Slide"), QStringLiteral("edit-delete"));
    auto present = m_contextBar->addContextButton(i18nc("@action:button", "Start Slide Show Here"), QStringLiteral("view-presentation"));
    connect(duplicate, &QToolButton::clicked, this, [this] {
        duplicateSlide(m_slideModel->pageByIndex(m_contextBar->currentIndex()));
    });
    connect(remove, &QToolButton::clicked, this, [this] {
        if (auto *slide = m_slideModel->pageByIndex(m_contextBar->currentIndex())) {
            m_slideModel->removeSlides({slide});
        }
    });
    connect(present, &QToolButton::clicked, this, [this] {
        startSlideShow(m_slideModel->pageByIndex(m_contextBar->currentIndex()));
    });
    connect(view->kprDocument(), qOverload<KoPAPageBase *, int>(&KoPADocument::pageRemoved), m_contextBar, &KoViewItemContextBar::update);
    connect(m_slideModel, &QAbstractItemModel::rowsInserted, this, &KPrSlidesPanel::updateActions);
    connect(m_slideModel, &QAbstractItemModel::rowsRemoved, this, [this] {
        updateActiveSlide();
        updateActions();
    });
    connect(view->kopaCanvas()->toolProxy(), &KoToolProxy::selectionChanged, this, &KPrSlidesPanel::updateActions);

    updateCustomSlideShowsList();
    updateActiveSlide();
    updateThumbnailSize();
    updateActions();
}

KPrView *KPrSlidesPanel::view() const
{
    return m_view;
}

QSize KPrSlidesPanel::iconSize() const
{
    return m_iconSize;
}

void KPrSlidesPanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateThumbnailSize();
}

void KPrSlidesPanel::updateThumbnailSize()
{
    const int availableWidth = width() - 18 - m_slideList->verticalScrollBar()->sizeHint().width();
    const int size = qBound(48, availableWidth, m_thumbnailWidth);
    m_iconSize = QSize(size, size);
    m_customShowModel->setIconSize(m_iconSize);
    m_slideList->setIconSize(m_iconSize);
    m_customSlideList->setIconSize(m_iconSize);
}

bool KPrSlidesPanel::hasListFocus() const
{
    return m_slideList->hasFocus() || m_customSlideList->hasFocus();
}

void KPrSlidesPanel::updateActiveSlide()
{
    const int row = m_view->kprDocument()->pages().indexOf(m_view->activePage());
    const auto index = m_slideModel->index(row, 0, {});
    if (index.isValid() && index != m_slideList->currentIndex()) {
        m_slideList->setCurrentIndex(index);
    }
}

void KPrSlidesPanel::activateSlide(const QModelIndex &index)
{
    if (!m_slideList->hasFocus() || m_slideList->selectionModel()->selectedIndexes().size() > 1) {
        return;
    }
    auto *slide = m_slideModel->pageByIndex(index);
    if (slide && slide != m_view->activePage()) {
        m_view->proxyObject->updateActivePage(slide);
    }
}

QList<KoPAPageBase *> KPrSlidesPanel::selectedSlides() const
{
    auto indexes = m_slideList->selectionModel()->selectedIndexes();
    std::sort(indexes.begin(), indexes.end());
    QList<KoPAPageBase *> slides;
    for (const auto &index : indexes) {
        if (auto *slide = m_slideModel->pageByIndex(index)) {
            slides.append(slide);
        }
    }
    return slides;
}

void KPrSlidesPanel::selectSlides(const QList<KoPAPageBase *> &slides)
{
    QItemSelection selection;
    for (auto *slide : slides) {
        const auto index = m_slideModel->index(m_view->kprDocument()->pageIndex(slide), 0, {});
        selection.select(index, index);
    }
    m_slideList->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
}

void KPrSlidesPanel::selectAllSlides()
{
    (m_customSlideList->hasFocus() ? m_customSlideList : m_slideList)->selectAll();
}

void KPrSlidesPanel::deselectSlides()
{
    (m_customSlideList->hasFocus() ? m_customSlideList : m_slideList)->clearSelection();
}

void KPrSlidesPanel::updateActions()
{
    const auto slides = selectedSlides();
    const auto pages = m_view->kprDocument()->pages();
    const bool hasSelection = !slides.isEmpty();
    const bool canDelete = hasSelection && slides.size() < pages.size();
    m_removeSlide->setEnabled(canDelete);
    m_moveUp->setEnabled(!pages.isEmpty() && hasSelection && slides.first() != pages.first());
    m_moveDown->setEnabled(!pages.isEmpty() && hasSelection && slides.last() != pages.last());
    const bool hasCustomShow = m_customShowList->currentIndex() > 0;
    const bool customSelection = m_customSlideList->selectionModel()->hasSelection();
    m_removeCustomShow->setEnabled(hasCustomShow);
    m_addToCustomShow->setEnabled(hasCustomShow && hasSelection);
    m_removeFromCustomShow->setEnabled(hasCustomShow && customSelection);
    m_view->copyController()->setApplicationSelection(m_slideList->hasFocus() && hasSelection, hasListFocus());
    m_view->cutController()->setApplicationSelection(m_slideList->hasFocus() && canDelete, hasListFocus());
    m_view->deleteSelectionAction()->setEnabled(m_customSlideList->hasFocus() ? customSelection
                                                    : m_slideList->hasFocus() ? canDelete
                                                                              : m_view->kopaCanvas()->toolProxy()->hasSelection());
}

void KPrSlidesPanel::moveSlides(int direction)
{
    const auto slides = selectedSlides();
    if (slides.isEmpty()) {
        return;
    }
    const auto pages = m_view->kprDocument()->pages();
    const int target = direction < 0 ? pages.indexOf(slides.first()) - 2 : pages.indexOf(slides.last()) + 1;
    m_slideModel->moveSlides(slides, pages.value(target));
}

void KPrSlidesPanel::deleteSelection()
{
    if (m_customSlideList->hasFocus()) {
        deleteSlidesFromCustomShow();
    } else {
        deleteSlides();
    }
}

void KPrSlidesPanel::deleteSlides()
{
    m_slideModel->removeSlides(selectedSlides());
}

void KPrSlidesPanel::copySlides()
{
    m_slideModel->copySlides(selectedSlides());
}

void KPrSlidesPanel::cutSlides()
{
    const auto slides = selectedSlides();
    if (!slides.isEmpty() && slides.size() < m_view->kprDocument()->pageCount()) {
        m_slideModel->copySlides(slides);
        m_slideModel->removeSlides(slides);
    }
}

void KPrSlidesPanel::pasteSlides()
{
    m_slideModel->pasteSlides();
}

void KPrSlidesPanel::duplicateSlide(KoPAPageBase *slide)
{
    if (slide) {
        m_view->proxyObject->updateActivePage(slide);
        if (m_slideModel->copySlides({slide})) {
            pasteSlides();
        }
    }
}

void KPrSlidesPanel::startSlideShow(KoPAPageBase *slide)
{
    if (slide) {
        m_view->proxyObject->updateActivePage(slide);
        m_view->startPresentation();
    }
}

void KPrSlidesPanel::showSlideMenu(const QPoint &position)
{
    QMenu menu(this);
    const auto index = m_slideList->indexAt(m_slideList->viewport()->mapFromGlobal(position));
    populateSlideMenu(&menu, index.isValid() ? index : m_slideList->currentIndex());
    menu.exec(position);
}

void KPrSlidesPanel::populateSlideMenu(QMenu *menu, const QModelIndex &index)
{
    const auto selection = selectedSlides();
    const bool canDelete = m_removeSlide->isEnabled();
    menu->addAction(koIcon("list-add"), i18nc("@action:inmenu", "Add Slide"), m_slideModel, &KPrSlidesSorterDocumentModel::addNewSlide);
    menu->addAction(koIcon("edit-delete"), i18nc("@action:inmenu", "Delete Selected Slides"), this, &KPrSlidesPanel::deleteSlides)->setEnabled(canDelete);
    if (index.isValid() && selection.size() == 1) {
        const QPersistentModelIndex target(index);
        menu->addAction(koIcon("edit-rename"), i18nc("@action:inmenu", "Rename Slide"), this, [this, target] {
            m_slideList->edit(target);
        });
        menu->addAction(koIcon("edit-copy"), i18nc("@action:inmenu", "Duplicate Slide"), this, [this, target] {
            duplicateSlide(m_slideModel->pageByIndex(target));
        });
        menu->addAction(koIcon("view-presentation"), i18nc("@action:inmenu", "Start Slide Show Here"), this, [this, target] {
            startSlideShow(m_slideModel->pageByIndex(target));
        });
    }
    menu->addSeparator();
    menu->addAction(koIcon("edit-cut"), i18nc("@action:inmenu", "Cut"), this, &KPrSlidesPanel::cutSlides)->setEnabled(canDelete);
    menu->addAction(koIcon("edit-copy"), i18nc("@action:inmenu", "Copy"), this, &KPrSlidesPanel::copySlides)->setEnabled(!selection.isEmpty());
    menu->addAction(koIcon("edit-paste"), i18nc("@action:inmenu", "Paste"), this, &KPrSlidesPanel::pasteSlides);
    menu->addSeparator();
    auto customShows = menu->addAction(i18nc("@action:inmenu", "Custom Slide Shows"));
    customShows->setCheckable(true);
    customShows->setChecked(!m_customShowControls->isHidden());
    connect(customShows, &QAction::toggled, this, [this](bool show) {
        m_customShowControls->setVisible(show);
        m_customSlideList->setVisible(show && m_customShowList->currentIndex() > 0);
    });
}

void KPrSlidesPanel::showCustomSlideMenu(const QPoint &position)
{
    QMenu menu(this);
    menu.addAction(koIcon("edit-delete"), i18nc("@action:inmenu", "Remove Selected Slides"), this, &KPrSlidesPanel::deleteSlidesFromCustomShow)
        ->setEnabled(m_removeFromCustomShow->isEnabled());
    menu.exec(position);
}

void KPrSlidesPanel::showCustomSlideShows(const QString &name)
{
    m_customShowControls->show();
    m_view->kprDocument()->setActiveCustomSlideShow(name);
    setCustomSlideShow(name);
    m_customShowList->setFocus();
}

void KPrSlidesPanel::updateCustomSlideShowsList()
{
    const QSignalBlocker blocker(m_customShowList);
    m_customShowList->clear();
    m_customShowList->addItem(i18nc("@item:inlistbox", "All slides"));
    m_customShowList->addItems(m_customShowModel->customShowsNamesList());
    setCustomSlideShow(m_view->kprDocument()->activeCustomSlideShow());
}

void KPrSlidesPanel::setCustomSlideShow(const QString &name)
{
    const QSignalBlocker blocker(m_customShowList);
    const int index = name.isEmpty() ? 0 : qMax(0, m_customShowList->findText(name));
    m_customShowList->setCurrentIndex(index);
    m_customShowList->setEditable(index > 0);
    if (index > 0) {
        connect(m_customShowList->lineEdit(), &QLineEdit::editingFinished, this, &KPrSlidesPanel::renameCustomSlideShow, Qt::UniqueConnection);
        m_customShowModel->setActiveSlideShow(name);
    }
    m_customSlideList->setVisible(index > 0 && !m_customShowControls->isHidden());
    updateActions();
}

void KPrSlidesPanel::addCustomSlideShow()
{
    const auto names = m_customShowModel->customShowsNamesList();
    int number = 1;
    QString name;
    do {
        name = i18nc("@item:inlistbox Default name for a new custom slide show", "Slide Show %1", number++);
    } while (names.contains(name));
    m_customShowModel->addNewCustomShow(name);
}

void KPrSlidesPanel::removeCustomSlideShow()
{
    m_customShowModel->removeCustomShow(m_customShowModel->activeCustomSlideShow());
}

void KPrSlidesPanel::renameCustomSlideShow()
{
    const QString name = m_customShowList->currentText().trimmed();
    const QString previous = m_customShowModel->activeCustomSlideShow();
    if (name == previous) {
        return;
    }
    if (name.isEmpty() || m_customShowModel->customShowsNamesList().contains(name)) {
        m_customShowList->setEditText(previous);
        KMessageBox::error(this, i18nc("@info", "Enter a unique name for the custom slide show."));
        return;
    }
    m_customShowModel->renameCustomShow(previous, name);
}

void KPrSlidesPanel::addSlidesToCustomShow()
{
    const int row = m_customSlideList->currentIndex().isValid() ? m_customSlideList->currentIndex().row() + 1 : 0;
    m_customShowModel->addSlides(selectedSlides(), row);
}

void KPrSlidesPanel::deleteSlidesFromCustomShow()
{
    const auto indexes = m_customSlideList->selectionModel()->selectedIndexes();
    if (!indexes.isEmpty()) {
        m_customShowModel->removeSlidesByIndexes(indexes);
    }
}

void KPrSlidesPanel::selectCustomShowPages(int start, int count)
{
    if (start >= 0 && count > 0) {
        QItemSelection selection(m_customShowModel->index(start, 0, {}), m_customShowModel->index(start + count - 1, 0, {}));
        m_customSlideList->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
    }
}
