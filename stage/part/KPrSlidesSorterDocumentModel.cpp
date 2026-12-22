/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2011 Paul Mendez <paulestebanms@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KPrSlidesSorterDocumentModel.h"

#include "KPrDocument.h"
#include "KPrSlidesPanel.h"
#include "KPrView.h"
#include "StageDebug.h"
#include "commands/KPrDeleteSlidesCommand.h"

// Calligra headers
#include <KoDrag.h>
#include <KoIcon.h>
#include <KoPADocument.h>
#include <KoPAOdfPageSaveHelper.h>
#include <KoPAPageBase.h>
#include <KoPAPageMoveCommand.h>
#include <KoPAView.h>
#include <KoPAViewBase.h>
#include <KoShapeRenameCommand.h>

// Qt Headers
#include <QApplication>
#include <QMenu>
#include <QMimeData>

KPrSlidesSorterDocumentModel::KPrSlidesSorterDocumentModel(KPrSlidesPanel *panel, QWidget *parent, KoPADocument *document)
    : QAbstractListModel(parent)
    , m_document(document)
    , m_panel(panel)
    , m_slides(document->pages())
{
    connect(document, &KoPADocument::pageAdded, this, &KPrSlidesSorterDocumentModel::slideAdded);
    connect(document, qOverload<KoPAPageBase *, int>(&KoPADocument::pageRemoved), this, &KPrSlidesSorterDocumentModel::slideRemoved);
    connect(document, &KoPADocument::update, this, [this](KoPAPageBase *page) {
        const auto item = index(m_slides.indexOf(page), 0, {});
        if (item.isValid()) {
            Q_EMIT dataChanged(item, item);
        }
    });
}

Qt::DropActions KPrSlidesSorterDocumentModel::supportedDragActions() const
{
    return Qt::MoveAction;
}

KPrSlidesSorterDocumentModel::~KPrSlidesSorterDocumentModel() = default;

void KPrSlidesSorterDocumentModel::slideAdded(KoPAPageBase *slide)
{
    const int row = m_document->pages().indexOf(slide);
    if (row >= 0) {
        beginInsertRows({}, row, row);
        m_slides.insert(row, slide);
        endInsertRows();
    }
}

void KPrSlidesSorterDocumentModel::slideRemoved(KoPAPageBase *slide)
{
    const int row = m_slides.indexOf(slide);
    if (row >= 0) {
        beginRemoveRows({}, row, row);
        m_slides.removeAt(row);
        endRemoveRows();
    }
}

QModelIndex KPrSlidesSorterDocumentModel::index(int row, int column, const QModelIndex &parent) const
{
    return hasIndex(row, column, parent) ? createIndex(row, column, m_slides.at(row)) : QModelIndex();
}

QVariant KPrSlidesSorterDocumentModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !m_document) {
        return QVariant();
    }

    Q_ASSERT(index.model() == this);
    KoPAPageBase *page = pageByIndex(index);

    switch (role) {
    case Qt::DisplayRole: {
        QString name = i18n("Unknown");
        if (page) {
            name = page->name();
            if (name.isEmpty()) {
                // Default case
                name = i18n("Slide %1", m_document->pageIndex(page) + 1);
            }
        }
        return name;
    }
    case Qt::DecorationRole: {
        return QIcon(page->thumbnail(m_panel->iconSize()));
    }
    case Qt::EditRole: {
        return page->name();
    }
    default:
        return QVariant();
    }
}

bool KPrSlidesSorterDocumentModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || !m_document) {
        return false;
    }

    Q_ASSERT(index.model() == this);
    Q_ASSERT(index.internalPointer());

    KoShape *shape = static_cast<KoShape *>(index.internalPointer());
    switch (role) {
    case Qt::EditRole: {
        KUndo2Command *cmd = new KoShapeRenameCommand(shape, value.toString());
        // TODO 2.1 use different text for the command if e.g. it is a page/slide or layer
        m_document->addCommand(cmd);
        break;
    }
    default:
        return false;
    }

    Q_EMIT dataChanged(index, index);
    return true;
}

int KPrSlidesSorterDocumentModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_slides.size();
}

QStringList KPrSlidesSorterDocumentModel::mimeTypes() const
{
    return QStringList() << "application/x-calligra-sliderssorter";
}

QMimeData *KPrSlidesSorterDocumentModel::mimeData(const QModelIndexList &indexes) const
{
    // check if there is data to encode
    if (!indexes.count()) {
        return nullptr;
    }

    // check if we support a format
    QStringList types = mimeTypes();
    if (types.isEmpty()) {
        return nullptr;
    }

    QMimeData *data = new QMimeData();
    QString format = types[0];
    QByteArray encoded;
    QDataStream stream(&encoded, QIODeviceBase::WriteOnly);

    // encode the data
    QModelIndexList::ConstIterator it = indexes.begin();
    //  order slides
    QMap<int, KoPAPageBase *> map;
    for (; it != indexes.end(); ++it) {
        map.insert(m_document->pages(false).indexOf((KoPAPageBase *)it->internalPointer()), (KoPAPageBase *)it->internalPointer());
    }

    QList<KoPAPageBase *> slides = map.values();

    for (KoPAPageBase *slide : std::as_const(slides)) {
        stream << QVariant::fromValue(qulonglong((void *)slide));
    }

    data->setData(format, encoded);
    return data;
}

Qt::DropActions KPrSlidesSorterDocumentModel::supportedDropActions() const
{
    return Qt::MoveAction | Qt::CopyAction;
}

Qt::ItemFlags KPrSlidesSorterDocumentModel::flags(const QModelIndex &index) const
{
    if (!m_document) {
        return {};
    }

    Qt::ItemFlags defaultFlags = QAbstractListModel::flags(index);

    if (index.isValid()) {
        return Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled | Qt::ItemIsEditable | defaultFlags;
    } else {
        return Qt::ItemIsDropEnabled | defaultFlags;
    }
}

bool KPrSlidesSorterDocumentModel::dropMimeData(const QMimeData *data, Qt::DropAction action, int row, int column, const QModelIndex &parent)
{
    if (action == Qt::IgnoreAction) {
        return true;
    }

    if (!data->hasFormat("application/x-calligra-sliderssorter") || (column > 0)) {
        return false;
    }

    QByteArray encoded = data->data("application/x-calligra-sliderssorter");
    QDataStream stream(&encoded, QIODeviceBase::ReadOnly);
    QList<KoPAPageBase *> slides;

    // decode the data
    while (!stream.atEnd()) {
        QVariant v;
        stream >> v;
        slides.append(static_cast<KoPAPageBase *>((void *)v.value<qulonglong>()));
    }

    if (slides.empty()) {
        return false;
    }

    int beginRow;

    if (row != -1) {
        beginRow = row;
    } else if (parent.isValid()) {
        beginRow = parent.row();
    } else {
        beginRow = rowCount(QModelIndex());
    }

    KoPAPageBase *pageAfter = nullptr;

    if ((beginRow - 1) >= 0) {
        pageAfter = m_document->pageByIndex(beginRow - 1, false);
    }

    if (!slides.empty()) {
        doDrop(slides, pageAfter, action);
    }

    return true;
}

void KPrSlidesSorterDocumentModel::doDrop(QList<KoPAPageBase *> slides, KoPAPageBase *pageAfter, Qt::DropAction action)
{
    Qt::KeyboardModifiers modifiers = QApplication::keyboardModifiers();
    bool enableMove = true;

    const auto allAllSlides = slides;
    for (KoPAPageBase *slide : allAllSlides) {
        if (!m_document->pages(false).contains(slide)) {
            KoPAPageBase *newSlide = slide;
            slides.replace(slides.indexOf(slide), newSlide);
            enableMove = false;
            break;
        }
    }

    if (((modifiers & Qt::ControlModifier) == 0) && ((modifiers & Qt::ShiftModifier) == 0)) {
        QMenu popup;
        QString seq = QKeySequence(Qt::ShiftModifier).toString();
        seq.chop(1);
        QAction *popupMoveAction = new QAction(i18n("&Move Here") + '\t' + seq, this);
        popupMoveAction->setIcon(koIconFallback("edit-move", "go-jump"));
        seq = QKeySequence(Qt::ControlModifier).toString();
        seq.chop(1);
        QAction *popupCopyAction = new QAction(i18n("&Copy Here") + '\t' + seq, this);
        popupCopyAction->setIcon(koIcon("edit-copy"));
        seq = QKeySequence(Qt::ControlModifier | Qt::ShiftModifier).toString();
        seq.chop(1);
        QAction *popupCancelAction = new QAction(i18n("C&ancel") + '\t' + QKeySequence(Qt::Key_Escape).toString(), this);
        popupCancelAction->setIcon(koIcon("process-stop"));

        if (enableMove) {
            popup.addAction(popupMoveAction);
        }
        popup.addAction(popupCopyAction);
        popup.addSeparator();
        popup.addAction(popupCancelAction);

        QAction *result = popup.exec(QCursor::pos());

        if (result == popupCopyAction) {
            action = Qt::CopyAction;
        } else if (result == popupMoveAction) {
            action = Qt::MoveAction;
        } else {
            return;
        }
    } else if ((modifiers & Qt::ControlModifier) != 0) {
        action = Qt::CopyAction;
    } else if ((modifiers & Qt::ShiftModifier) != 0) {
        action = Qt::MoveAction;
    } else {
        return;
    }

    switch (action) {
    case Qt::MoveAction: {
        // You can't move slides that not belong to the current document
        const auto allSlides = slides;
        for (KoPAPageBase *slide : allSlides) {
            if (!m_document->pages(false).contains(slide)) {
                slides.removeAll(slide);
            }
        }
        if (slides.isEmpty()) {
            return;
        }
        moveSlides(slides, pageAfter);
        return;
    }
    case Qt::CopyAction: {
        copySlides(slides);
        m_panel->view()->proxyObject->updateActivePage(pageAfter);
        pasteSlides();
        m_panel->view()->proxyObject->updateActivePage(slides.first());
        m_panel->selectSlides(slides);
        return;
    }
    default:
        debugStage << "Unknown action:" << (int)action;
        return;
    }
}

KoPAPageBase *KPrSlidesSorterDocumentModel::pageByIndex(const QModelIndex &index) const
{
    return index.model() == this ? m_slides.value(index.row()) : nullptr;
}

bool KPrSlidesSorterDocumentModel::removeSlides(const QList<KoPAPageBase *> &slides)
{
    if (!slides.empty() && m_document->pages().count() > slides.count()) {
        KPrDocument *doc = static_cast<KPrDocument *>(m_document);
        KUndo2Command *cmd = new KPrDeleteSlidesCommand(doc, slides);
        if (cmd) {
            m_document->addCommand(cmd);
            return true;
        }
    }
    return false;
}

bool KPrSlidesSorterDocumentModel::addNewSlide()
{
    KoPAView *view = dynamic_cast<KoPAView *>(m_panel->view());
    if (view) {
        view->insertPage();
        return true;
    }
    return false;
}

bool KPrSlidesSorterDocumentModel::copySlides(const QList<KoPAPageBase *> &slides)
{
    if (!slides.empty()) {
        // Copy Pages
        KoPAOdfPageSaveHelper saveHelper(m_document, slides);
        KoDrag drag;
        drag.setOdf(KoOdf::mimeType(m_document->documentType()), saveHelper);
        drag.addToClipboard();
        return true;
    }
    return false;
}

bool KPrSlidesSorterDocumentModel::pasteSlides()
{
    KoPAView *view = dynamic_cast<KoPAView *>(m_panel->view());
    if (view) {
        view->pagePaste();
        return true;
    }
    return false;
}

bool KPrSlidesSorterDocumentModel::moveSlides(const QList<KoPAPageBase *> &slides, KoPAPageBase *pageAfter)
{
    if (slides.isEmpty() || slides.size() >= m_slides.size()) {
        return false;
    }
    while (pageAfter && slides.contains(pageAfter)) {
        pageAfter = m_slides.value(m_slides.indexOf(pageAfter) - 1);
    }
    KoPAPageMoveCommand *command = new KoPAPageMoveCommand(m_document, slides, pageAfter);
    if (command) {
        m_document->addCommand(command);
        m_panel->view()->proxyObject->updateActivePage(slides.first());
        m_panel->selectSlides(slides);
        return true;
    }
    return false;
}
