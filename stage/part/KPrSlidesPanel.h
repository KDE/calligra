/*
 * SPDX-FileCopyrightText: 2010 Jean-Nicolas Artaud <jeannicolasartaud@gmail.com>
 * SPDX-FileCopyrightText: 2011 Paul Mendez <paulestebanms@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QWidget>

class KPrView;
class KPrSlidesManagerView;
class KPrSlidesSorterDocumentModel;
class KPrCustomSlideShowsModel;
class KoPAPageBase;
class KoViewItemContextBar;
class QComboBox;
class QMenu;
class QSplitter;
class QToolButton;

class KPrSlidesPanel : public QWidget
{
public:
    explicit KPrSlidesPanel(KPrView *view, QWidget *parent);

    KPrView *view() const;
    QSize iconSize() const;
    void selectSlides(const QList<KoPAPageBase *> &slides);
    void showCustomSlideShows(const QString &name);
    bool hasListFocus() const;
    void deleteSelection();
    void pasteSlides();
    void selectAllSlides();
    void deselectSlides();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QList<KoPAPageBase *> selectedSlides() const;
    void updateActiveSlide();
    void activateSlide(const QModelIndex &index);
    void updateActions();
    void updateThumbnailSize();
    void moveSlides(int direction);
    void deleteSlides();
    void cutSlides();
    void copySlides();
    void duplicateSlide(KoPAPageBase *slide);
    void startSlideShow(KoPAPageBase *slide);
    void showSlideMenu(const QPoint &position);
    void showCustomSlideMenu(const QPoint &position);
    void populateSlideMenu(QMenu *menu, const QModelIndex &index);

    void updateCustomSlideShowsList();
    void setCustomSlideShow(const QString &name);
    void addCustomSlideShow();
    void removeCustomSlideShow();
    void renameCustomSlideShow();
    void addSlidesToCustomShow();
    void deleteSlidesFromCustomShow();
    void selectCustomShowPages(int start, int count);

    KPrView *const m_view;
    KPrSlidesManagerView *m_slideList;
    KPrSlidesManagerView *m_customSlideList;
    KPrSlidesSorterDocumentModel *m_slideModel;
    KPrCustomSlideShowsModel *m_customShowModel;
    KoViewItemContextBar *m_contextBar;
    QSplitter *m_splitter;
    QWidget *m_customShowControls;
    QComboBox *m_customShowList;
    QToolButton *m_removeSlide;
    QToolButton *m_moveUp;
    QToolButton *m_moveDown;
    QToolButton *m_removeCustomShow;
    QToolButton *m_addToCustomShow;
    QToolButton *m_removeFromCustomShow;
    QSize m_iconSize;
    int m_thumbnailWidth = 180;
};
