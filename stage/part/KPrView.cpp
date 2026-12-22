/* This file is part of the KDE project
   SPDX-FileCopyrightText: 2006-2007 Thorsten Zachmann <zachmann@kde.org>
   SPDX-FileCopyrightText: 2008 Carlos Licea <carlos.licea@kdemail.org>
   SPDX-FileCopyrightText: 2009-2010 Benjamin Port <port.benjamin@gmail.com>
   SPDX-FileCopyrightText: 2009 Yannick Motta <yannick.motta@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "KPrView.h"

#include <QActionGroup>
#include <QDockWidget>
#include <QFileDialog>
#include <QSinglePointEvent>
#include <QStatusBar>
#include <QUrl>

#include <KActionCollection>
#include <KActionMenu>
#include <KLocalizedString>
#include <KSharedConfig>
#include <ktoggleaction.h>

#include <KoIcon.h>

#include <KoComponentData.h>
#include <KoDocumentInfo.h>
#include <KoInteractionTool.h>
#include <KoMainWindow.h>
#include <KoModeBoxFactory.h>
#include <KoPACanvasBase.h>
#include <KoPADocumentStructureDocker.h>
#include <KoPageLayout.h>
#include <KoSelection.h>
#include <KoShapeLayer.h>
#include <KoShapeManager.h>
#include <KoToolManager.h>
#include <KoZoomController.h>
#include <tools/backgroundTool/KoPABackgroundTool.h>

#include "KPrDocument.h"
#include "KPrMasterPage.h"
#include "KPrPage.h"
#include "KPrPageApplicationData.h"
#include "KPrPart.h"

#ifdef WITH_QTDBUS
#include "KPrViewAdaptor.h"
#endif

#include "KPrCustomSlideShows.h"
#include "KPrFactory.h"
#include "KPrHtmlExport.h"
#include "KPrPageLayoutWidget.h"
#include "KPrPageSelectStrategyActive.h"
#include "KPrPicturesImport.h"
#include "KPrShapeManagerDisplayMasterStrategy.h"
#include "KPrSlidesPanel.h"
#include "KPrViewModeNotes.h"
#include "KPrViewModePresentation.h"
#include "commands/KPrAnimationCreateCommand.h"
#include "ui/KPrConfigurePresenterViewDialog.h"
#include "ui/KPrConfigureSlideShowDialog.h"
#include "ui/KPrHtmlExportDialog.h"

#include "KPrPdfPrintJob.h"

namespace
{
const auto slideDesignToolId = QStringLiteral("KoPABackgroundTool");
const auto shapeToolId = QStringLiteral(KoInteractionTool_ID);
const auto connectionToolId = QStringLiteral("ConnectionTool");
}

KPrView::KPrView(KPrPart *part, KPrDocument *document, QWidget *parent)
    : KoPAView(part, document, KoPAView::ModeBox, parent)
    , m_part(part)
    , m_presentationMode(new KPrViewModePresentation(this, kopaCanvas()))
    , m_normalMode(viewMode())
    , m_notesMode(new KPrViewModeNotes(this, kopaCanvas()))
#ifdef WITH_QTDBUS
    , m_dbus(new KPrViewAdaptor(this))
#endif
{
    m_normalMode->setName(i18n("Normal"));
    initGUI();
    initActions();

    // Change strings because in Stage it's called slides and not pages
    actionCollection()->action("view_masterpages")->setText(i18n("Show Master Slides"));
    actionCollection()->action("import_document")->setText(i18n("Import Slideshow..."));
    actionCollection()->action("page_insertpage")->setText(i18n("Insert Slide"));
    actionCollection()->action("page_insertpage")->setToolTip(i18n("Insert a new slide after the current one"));
    actionCollection()->action("page_insertpage")->setWhatsThis(i18n("Insert a new slide after the current one"));
    actionCollection()->action("page_copypage")->setText(i18n("Copy Slide"));
    actionCollection()->action("page_copypage")->setToolTip(i18n("Copy the current slide"));
    actionCollection()->action("page_copypage")->setWhatsThis(i18n("Copy the current slide"));
    actionCollection()->action("page_deletepage")->setText(i18n("Delete Slide"));
    actionCollection()->action("page_deletepage")->setToolTip(i18n("Delete the current slide"));
    actionCollection()->action("page_deletepage")->setWhatsThis(i18n("Delete the current slide"));
    actionCollection()->action("format_masterpage")->setText(i18n("Master Slide..."));
    actionCollection()->action("page_previous")->setText(i18n("Previous Slide"));
    actionCollection()->action("page_previous")->setToolTip(i18n("Go to previous slide"));
    actionCollection()->action("page_previous")->setWhatsThis(i18n("Go to previous slide"));
    actionCollection()->action("page_next")->setText(i18n("Next Slide"));
    actionCollection()->action("page_next")->setToolTip(i18n("Go to next slide"));
    actionCollection()->action("page_next")->setWhatsThis(i18n("Go to next slide"));
    actionCollection()->action("page_first")->setText(i18n("First Slide"));
    actionCollection()->action("page_first")->setToolTip(i18n("Go to first slide"));
    actionCollection()->action("page_first")->setWhatsThis(i18n("Go to first slide"));
    actionCollection()->action("page_last")->setText(i18n("Last Slide"));
    actionCollection()->action("page_last")->setToolTip(i18n("Go to last slide"));
    actionCollection()->action("page_last")->setWhatsThis(i18n("Go to last slide"));
    actionCollection()->action("configure")->setText(i18n("Configure Stage..."));

    masterShapeManager()->setPaintingStrategy(new KPrShapeManagerDisplayMasterStrategy(masterShapeManager(), new KPrPageSelectStrategyActive(kopaCanvas())));

    connect(zoomController(), &KoZoomController::zoomChanged, this, &KPrView::zoomChanged);

    setAcceptDrops(true);
}

KPrView::~KPrView()
{
    if (m_toolsDock) {
        kopaCanvas()->canvasWidget()->removeEventFilter(this);
    }
    stopPresentation();
    saveZoomConfig(zoomMode(), zoom());
    delete m_presentationMode;
    delete m_notesMode;
    delete m_slidesPanel;
}

KoViewConverter *KPrView::viewConverter(KoPACanvasBase *canvas)
{
    Q_ASSERT(viewMode());
    return viewMode()->viewConverter(canvas);
}

KPrDocument *KPrView::kprDocument() const
{
    return static_cast<KPrDocument *>(kopaDocument());
}

#ifdef WITH_QTDBUS
KPrViewAdaptor *KPrView::dbusObject() const
{
    return m_dbus;
}
#endif

KPrViewModePresentation *KPrView::presentationMode() const
{
    return m_presentationMode;
}

bool KPrView::isPresentationRunning() const
{
    return (viewMode() == m_presentationMode);
}

void KPrView::drawOnPresentation()
{
    if (isPresentationRunning()) {
        m_presentationMode->presentationTool()->drawOnPresentation();
    }
}

void KPrView::highlightPresentation()
{
    if (isPresentationRunning()) {
        m_presentationMode->presentationTool()->highlightPresentation();
    }
}

void KPrView::blackPresentation()
{
    if (isPresentationRunning()) {
        m_presentationMode->presentationTool()->blackPresentation();
    }
}

void KPrView::showStatusBar(bool toggled)
{
    statusBar()->setVisible(toggled);
}

void KPrView::initGUI()
{
    auto *manager = KoToolManager::instance();
    auto *designTool = dynamic_cast<KoPABackgroundTool *>(manager->toolById(kopaCanvas(), slideDesignToolId));
    if (designTool) {
        KPrPageLayoutWidget *plw = new KPrPageLayoutWidget();
        plw->setView(this);
        designTool->addOptionWidget(plw);
        if (mainWindow() && koDocument()->isReadWrite()) {
            m_toolsDock = mainWindow()->findChild<QDockWidget *>(QStringLiteral("ModeBox"), Qt::FindDirectChildrenOnly);
        }
        if (m_toolsDock) {
            kopaCanvas()->canvasWidget()->installEventFilter(this);
            connect(shapeManager()->selection(), &KoSelection::selectionChanged, this, &KPrView::updateSlideTools);
            connect(manager, &KoToolManager::changedTool, this, &KPrView::updateSlideTools, Qt::QueuedConnection);
            connect(proxyObject, &KoPAViewProxyObject::activePageChanged, this, &KPrView::updateSlideTools, Qt::QueuedConnection);
            updateSlideTools();
        }
    }
    if (mainWindow() && koDocument()->isReadWrite()) {
        auto *docker = documentStructureDocker();
        m_slidesPanel = new KPrSlidesPanel(this, docker);
        docker->setPageListWidget(m_slidesPanel);
    }
    KConfigGroup group(KSharedConfig::openConfig(), "stage");
    if (!group.hasKey("State")) {
        QString state =
            "AAAA/wAAAAD9AAAAAgAAAAAAAAEHAAACdfwCAAAAA/sAAAAOAFQAbwBvAGwAQgBvAHgBAAAAUgAAAF8AAABIAP////"
            "sAAAAuAEsAbwBTAGgAYQBwAGUAQwBvAGwAbABlAGMAdABpAG8AbgBEAG8AYwBrAGUAcgEAAAC0AAAAZQAAAE0A////"
            "+wAAACoAZABvAGMAdQBtAGUAbgB0ACAAcwBlAGMAdABpAG8AbgAgAHYAaQBlAHcBAAABHAAAAasAAABvAP///"
            "wAAAAEAAADlAAACdfwCAAAAEPsAAAAgAFMAaABhAHAAZQAgAFAAcgBvAHAAZQByAHQAaQBlAHMAAAAAAP////8AAAAYAP////"
            "sAAAAiAFMAaABhAGQAbwB3ACAAUAByAG8AcABlAHIAdABpAGUAcwAAAAAA/////wAAAJ8A////+wAAACQAUwBpAG0AcABsAGUAIABUAGUAeAB0ACAARQBkAGkAdABvAHIAAAAAAP////"
            "8AAAFOAP////sAAAAwAEQAZQBmAGEAdQBsAHQAVABvAG8AbABBAHIAcgBhAG4AZwBlAFcAaQBkAGcAZQB0AQAAAFIAAABOAAAATgD////"
            "7AAAAIgBEAGUAZgBhAHUAbAB0AFQAbwBvAGwAVwBpAGQAZwBlAHQBAAAAowAAAGMAAABjAP////"
            "sAAAAqAFMAbgBhAHAARwB1AGkAZABlAEMAbwBuAGYAaQBnAFcAaQBkAGcAZQB0AQAAAQkAAABQAAAAUAD////"
            "7AAAAIgBTAHQAcgBvAGsAZQAgAFAAcgBvAHAAZQByAHQAaQBlAHMBAAABXAAAALcAAAC3AP////sAAAAWAFMAdAB5AGwAZQBEAG8AYwBrAGUAcgEAAAIWAAAAWAAAAFgA////"
            "+wAAABgAUwBsAGkAZABlACAAbABhAHkAbwB1AHQBAAACcQAAAFYAAABWAP////"
            "sAAAAoAFAAaQBjAHQAdQByAGUAVABvAG8AbABGAGEAYwB0AG8AcgB5AEkAZAEAAAN6AAAAMQAAAAAAAAAA+"
            "wAAACQAVABlAHgAdABUAG8AbwBsAEYAYQBjAHQAbwByAHkAXwBJAEQBAAADJwAAAIQAAAAAAAAAAPsAAAAoAEMAZQBsAGwAVABvAG8AbABPAHAAdABpAG8AbgBXAGkAZABnAGUAdAEAAALBAAA"
            "A6gAAAAAAAAAA+"
            "wAAADAASwBvAFAAQQBCAGEAYwBrAGcAcgBvAHUAbgBkAFQAbwBvAGwAVwBpAGQAZwBlAHQBAAADnQAAAFgAAAAAAAAAAPsAAAAeAEQAdQBtAG0AeQBUAG8AbwBsAFcAaQBkAGcAZQB0AQAAAqg"
            "AAAAaAAAAAAAAAAD7AAAAKABQAGEAdAB0AGUAcgBuAE8AcAB0AGkAbwBuAHMAVwBpAGQAZwBlAHQBAAACxQAAAIYAAAAAAAAAAPsAAAAoAEsAYQByAGIAbwBuAFAAYQB0AHQAZQByAG4AQwBoA"
            "G8AbwBzAGUAcgEAAANOAAAAXQAAAAAAAAAAAAADfgAAAnUAAAAEAAAABAAAAAgAAAAI/AAAAAEAAAACAAAAAQAAABYAbQBhAGkAbgBUAG8AbwBsAEIAYQByAQAAAAAAAAVwAAAAAAAAAAA=";
        group.writeEntry("State", state);
    }
    initZoomConfig();
}

bool KPrView::eventFilter(QObject *watched, QEvent *event)
{
    if (m_toolsDock && watched == kopaCanvas()->canvasWidget()) {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::TabletPress:
            if (viewMode() == m_normalMode && static_cast<QSinglePointEvent *>(event)->button() == Qt::LeftButton) {
                m_selectingOnCanvas = true;
                auto *manager = KoToolManager::instance();
                if (manager->activeCanvasController() == canvasController() && manager->activeToolId() == slideDesignToolId) {
                    // Let Shape Handling receive the full gesture, including rubber-band selection.
                    manager->switchToolRequested(shapeToolId);
                }
            }
            break;
        case QEvent::MouseButtonRelease:
        case QEvent::TabletRelease:
        case QEvent::UngrabMouse:
            if (m_selectingOnCanvas && (event->type() == QEvent::UngrabMouse || static_cast<QSinglePointEvent *>(event)->button() == Qt::LeftButton)) {
                m_selectingOnCanvas = false;
                QMetaObject::invokeMethod(this, &KPrView::updateSlideTools, Qt::QueuedConnection);
            }
            break;
        default:
            break;
        }
    }
    return KoPAView::eventFilter(watched, event);
}

void KPrView::updateSlideTools()
{
    auto *manager = KoToolManager::instance();
    if (!m_toolsDock || manager->activeCanvasController() != canvasController()) {
        return;
    }

    const bool editingSlide = viewMode() == m_normalMode && activePage();
    const bool pageSelected = editingSlide && shapeManager()->selection()->count() == 0;
    if (pageSelected && m_selectingOnCanvas) {
        return;
    }

    const auto activeTool = manager->activeToolId();
    if (pageSelected && (activeTool == shapeToolId || activeTool == connectionToolId)) {
        manager->switchToolRequested(slideDesignToolId);
    }
    KoModeBoxFactory::setToolVisible(m_toolsDock, shapeToolId, !pageSelected);
    KoModeBoxFactory::setToolVisible(m_toolsDock, connectionToolId, !pageSelected);
    if (editingSlide && !pageSelected && activeTool == slideDesignToolId) {
        manager->switchToolRequested(shapeToolId);
    }
}

void KPrView::initActions()
{
    setComponentName(KPrFactory::componentData().componentName(), KPrFactory::componentData().componentDisplayName());
    if (!koDocument()->isReadWrite())
        setXMLFile("calligrastage_readonly.rc");
    else
        setXMLFile("calligrastage.rc");

    // do special stage stuff here
    m_actionExportHtml = new QAction(i18n("Export as HTML..."), this);
    actionCollection()->addAction("file_export_html", m_actionExportHtml);
    connect(m_actionExportHtml, &QAction::triggered, this, &KPrView::exportToHtml);

    m_actionViewModeNormal = new QAction(m_normalMode->name(), this);
    m_actionViewModeNormal->setCheckable(true);
    m_actionViewModeNormal->setChecked(true);
    actionCollection()->setDefaultShortcut(m_actionViewModeNormal, QKeySequence("CTRL+F5"));
    actionCollection()->addAction("view_normal", m_actionViewModeNormal);
    connect(m_actionViewModeNormal, &QAction::triggered, this, &KPrView::showNormal);

    m_actionViewModeNotes = new QAction(i18nc("@action:inmenu", "Notes Page"), this);
    m_actionViewModeNotes->setCheckable(true);
    actionCollection()->setDefaultShortcut(m_actionViewModeNotes, QKeySequence("CTRL+F6"));
    actionCollection()->addAction("view_notes", m_actionViewModeNotes);
    connect(m_actionViewModeNotes, &QAction::triggered, this, &KPrView::showNotes);

    if (m_slidesPanel) {
        auto *documentStructure = new KToggleAction(i18nc("@action:inmenu", "Show Document Structure"), this);
        actionCollection()->addAction("view_document_structure", documentStructure);
        auto *docker = documentStructureDocker();
        connect(documentStructure, &QAction::toggled, docker, &KoPADocumentStructureDocker::setShowDocumentStructure);
        connect(documentStructure, &QAction::triggered, docker, &QWidget::show);
    }

    if (QAction *action = actionCollection()->action("view_masterpages"))
        actionCollection()->setDefaultShortcut(action, QKeySequence("CTRL+F8"));

    m_actionInsertPictures = new QAction(i18n("Insert Pictures as Slides..."), this);
    actionCollection()->addAction("insert_pictures", m_actionInsertPictures);
    connect(m_actionInsertPictures, &QAction::triggered, this, &KPrView::insertPictures);

    QActionGroup *viewModesGroup = new QActionGroup(this);
    viewModesGroup->addAction(m_actionViewModeNormal);
    viewModesGroup->addAction(m_actionViewModeNotes);

    m_actionCreateAnimation = new QAction(i18n("Create Appear Animation"), this);
    actionCollection()->addAction("edit_createanimation", m_actionCreateAnimation);
    connect(m_actionCreateAnimation, &QAction::triggered, this, &KPrView::createAnimation);

    m_actionEditCustomSlideShows = new QAction(i18n("Edit Custom Slide Shows..."), this);
    actionCollection()->addAction("edit_customslideshows", m_actionEditCustomSlideShows);
    connect(m_actionEditCustomSlideShows, &QAction::triggered, this, &KPrView::editCustomSlideShows);

    KActionMenu *actionStartPresentation = new KActionMenu(koIcon("view-presentation"), i18n("Start Presentation"), this);
    actionCollection()->addAction("slideshow_start", actionStartPresentation);
    connect(actionStartPresentation, &QAction::triggered, this, &KPrView::startPresentation); // for the toolbar button
    QAction *action = new QAction(i18n("From Current Slide"), this);
    action->setShortcut(QKeySequence("Shift+F5"));
    actionStartPresentation->addAction(action);
    connect(action, &QAction::triggered, this, &KPrView::startPresentation);
    action = new QAction(i18n("From First Slide"), this);
    action->setShortcut(QKeySequence("F5"));
    actionStartPresentation->addAction(action);
    connect(action, &QAction::triggered, this, &KPrView::startPresentationFromBeginning);

    m_actionStopPresentation = new QAction(i18n("Stop presentation"), this);
    actionCollection()->addAction("slideshow_stop", m_actionStopPresentation);
    m_actionStopPresentation->setShortcut(Qt::Key_Escape);
    connect(m_actionStopPresentation, &QAction::triggered, this, &KPrView::stopPresentation);
    m_actionStopPresentation->setEnabled(false);

    KToggleAction *showStatusbarAction = new KToggleAction(i18n("Show Status Bar"), this);
    showStatusbarAction->setCheckedState(KGuiItem(i18n("Hide Status Bar")));
    showStatusbarAction->setToolTip(i18n("Shows or hides the status bar"));
    actionCollection()->addAction("showStatusBar", showStatusbarAction);
    connect(showStatusbarAction, &QAction::toggled, this, &KPrView::showStatusBar);

    // Update state of status bar action
    if (showStatusbarAction && statusBar()) {
        showStatusbarAction->setChecked(!statusBar()->isHidden());
    }

    action = new QAction(i18n("Configure Slide Show..."), this);
    actionCollection()->addAction("slideshow_configure", action);
    connect(action, &QAction::triggered, this, &KPrView::configureSlideShow);

    action = new QAction(i18n("Configure Presenter View..."), this);
    actionCollection()->addAction("slideshow_presenterview", action);
    connect(action, &QAction::triggered, this, &KPrView::configurePresenterView);

    m_actionDrawOnPresentation = new QAction(i18n("Draw on the presentation..."), this);
    actionCollection()->setDefaultShortcut(m_actionDrawOnPresentation, Qt::Key_P);
    m_actionDrawOnPresentation->setShortcutContext(Qt::ApplicationShortcut);
    actionCollection()->addAction("draw_on_presentation", m_actionDrawOnPresentation);
    connect(m_actionDrawOnPresentation, &QAction::triggered, this, &KPrView::drawOnPresentation);
    m_actionDrawOnPresentation->setEnabled(false);

    m_actionHighlightPresentation = new QAction(i18n("Highlight the presentation..."), this);
    actionCollection()->setDefaultShortcut(m_actionHighlightPresentation, Qt::Key_H);
    m_actionHighlightPresentation->setShortcutContext(Qt::ApplicationShortcut);
    actionCollection()->addAction("highlight_presentation", m_actionHighlightPresentation);
    connect(m_actionHighlightPresentation, &QAction::triggered, this, &KPrView::highlightPresentation);
    m_actionHighlightPresentation->setEnabled(false);

    m_actionBlackPresentation = new QAction(i18n("Blackscreen on the presentation..."), this);
    actionCollection()->setDefaultShortcut(m_actionBlackPresentation, Qt::Key_B);
    m_actionBlackPresentation->setShortcutContext(Qt::ApplicationShortcut);
    actionCollection()->addAction("black_presentation", m_actionBlackPresentation);
    connect(m_actionBlackPresentation, &QAction::triggered, this, &KPrView::blackPresentation);
    m_actionBlackPresentation->setEnabled(false);
}

void KPrView::startPresentation()
{
    m_actionDrawOnPresentation->setEnabled(true);
    m_actionHighlightPresentation->setEnabled(true);
    m_actionBlackPresentation->setEnabled(true);
    m_actionStopPresentation->setEnabled(true);
    setViewMode(m_presentationMode);
}

void KPrView::startPresentationFromBeginning()
{
    KPrDocument *doc = static_cast<KPrDocument *>(kopaDocument());
    QList<KoPAPageBase *> slideshow = doc->slideShow();
    if (!slideshow.isEmpty()) {
        setActivePage(slideshow.first());
    }
    startPresentation();
}

void KPrView::stopPresentation()
{
    m_actionDrawOnPresentation->setEnabled(false);
    m_actionHighlightPresentation->setEnabled(false);
    m_actionBlackPresentation->setEnabled(false);
    m_actionStopPresentation->setEnabled(false);

    if (isPresentationRunning()) {
        m_presentationMode->activateSavedViewMode();
    }
}

void KPrView::createAnimation()
{
    static int animationcount = 0;
    KoSelection *selection = kopaCanvas()->shapeManager()->selection();
    QList<KoShape *> selectedShapes = selection->selectedShapes();
    for (KoShape *shape : std::as_const(selectedShapes)) {
        Q_UNUSED(shape);
        /*KPrShapeAnimationOld * animation = new KPrAnimationMoveAppear( shape, animationcount );
        KPrDocument * doc = static_cast<KPrDocument *>( kopaDocument() );
        KPrAnimationCreateCommand * command = new KPrAnimationCreateCommand( doc, animation );
        kopaCanvas()->addCommand( command );*/
    }
    animationcount = (animationcount + 1) % 3;
}

void KPrView::showNormal()
{
    setViewMode(m_normalMode);
    QAction *action = actionCollection()->action("view_normal");
    if (action) {
        action->setChecked(true);
    }
}

void KPrView::showNotes()
{
    // Make sure that we are not in master mode
    // since notes master is not supported yet
    if (viewMode()->masterMode()) {
        actionCollection()->action("view_masterpages")->setChecked(false);
        setMasterMode(false);
    }
    setViewMode(m_notesMode);
    m_actionViewModeNotes->setChecked(true);
}

void KPrView::editCustomSlideShows()
{
    showCustomSlideShows(kprDocument()->activeCustomSlideShow());
}

void KPrView::showCustomSlideShows(const QString &name)
{
    if (!m_slidesPanel) {
        return;
    }
    if (viewMode()->masterMode()) {
        actionCollection()->action("view_masterpages")->setChecked(false);
        setMasterMode(false);
    }
    actionCollection()->action("view_document_structure")->setChecked(false);
    documentStructureDocker()->show();
    m_slidesPanel->showCustomSlideShows(name);
}

void KPrView::editPaste()
{
    if (m_slidesPanel && m_slidesPanel->hasListFocus()) {
        m_slidesPanel->pasteSlides();
    } else {
        KoPAView::editPaste();
    }
}

void KPrView::editDeleteSelection()
{
    if (m_slidesPanel && m_slidesPanel->hasListFocus()) {
        m_slidesPanel->deleteSelection();
    } else {
        KoPAView::editDeleteSelection();
    }
}

void KPrView::editSelectAll()
{
    if (m_slidesPanel && m_slidesPanel->hasListFocus()) {
        m_slidesPanel->selectAllSlides();
    } else {
        KoPAView::editSelectAll();
    }
}

void KPrView::editDeselectAll()
{
    if (m_slidesPanel && m_slidesPanel->hasListFocus()) {
        m_slidesPanel->deselectSlides();
    } else {
        KoPAView::editDeselectAll();
    }
}

void KPrView::configureSlideShow()
{
    KPrDocument *doc = static_cast<KPrDocument *>(kopaDocument());
    KPrConfigureSlideShowDialog *dialog = new KPrConfigureSlideShowDialog(doc, this);

    if (dialog->exec() == QDialog::Accepted) {
        doc->setActiveCustomSlideShow(dialog->activeCustomSlideShow());
    }
    delete dialog;
}

void KPrView::configurePresenterView()
{
    KPrDocument *doc = static_cast<KPrDocument *>(kopaDocument());
    KPrConfigurePresenterViewDialog *dialog = new KPrConfigurePresenterViewDialog(doc, this);

    if (dialog->exec() == QDialog::Accepted) {
        doc->setPresentationMonitor(dialog->presentationMonitor());
        doc->setPresenterViewEnabled(dialog->presenterViewEnabled());
    }
    delete dialog;
}

void KPrView::exportToHtml()
{
    KPrHtmlExportDialog *dialog = new KPrHtmlExportDialog(kopaDocument()->pages(),
                                                          koDocument()->documentInfo()->aboutInfo("title"),
                                                          koDocument()->documentInfo()->authorInfo("creator"),
                                                          this);
    if (dialog->exec() == QDialog::Accepted && !dialog->checkedSlides().isEmpty()) {
        // Get the export directory
        QUrl directoryUrl = QFileDialog::getExistingDirectoryUrl();
        if (directoryUrl.isValid()) {
            KPrHtmlExport exportHtml;
            exportHtml.exportHtml(KPrHtmlExport::Parameter(dialog->templateUrl(),
                                                           this,
                                                           dialog->checkedSlides(),
                                                           directoryUrl,
                                                           dialog->author(),
                                                           dialog->title(),
                                                           dialog->slidesNames(),
                                                           dialog->openBrowser()));
        }
    }
}

KoPrintJob *KPrView::createPdfPrintJob()
{
    return new KPrPdfPrintJob(kopaDocument(), this);
}

KoPageLayout KPrView::pageLayout() const
{
    KoPageLayout layout = KoPAView::pageLayout();
    layout.orientation = KoPageFormat::Landscape;
    return layout;
}

void KPrView::insertPictures()
{
    // Make sure that we are in the normal mode and not on master pages
    setViewMode(m_normalMode);
    if (viewMode()->masterMode()) {
        setMasterMode(false);
    }
    KPrPicturesImport pictureImport;
    pictureImport.import(this);
}

void KPrView::initZoomConfig()
{
    KSharedConfigPtr config = KPrFactory::componentData().config();
    int m_zoom = 100;
    KoZoomMode::Mode m_zoomMode = KoZoomMode::ZOOM_PAGE;

    if (config->hasGroup("Interface")) {
        const KConfigGroup interface = config->group("Interface");
        m_zoom = interface.readEntry("Zoom", m_zoom);
        m_zoomMode = static_cast<KoZoomMode::Mode>(interface.readEntry("ZoomMode", (int)m_zoomMode));
    }
    zoomController()->setZoom(m_zoomMode, m_zoom / 100.);
    setZoom(m_zoomMode, m_zoom);
    centerPage();
}

void KPrView::zoomChanged(KoZoomMode::Mode mode, qreal zoom)
{
    setZoom(mode, qRound(zoom * 100.));
}

void KPrView::saveZoomConfig(KoZoomMode::Mode mode, int zoom)
{
    KSharedConfigPtr config = KPrFactory::componentData().config();

    if (config->hasGroup("Interface")) {
        KConfigGroup interface = config->group("Interface");
        interface.writeEntry("Zoom", zoom);
        interface.writeEntry("ZoomMode", (int)mode);
    }
}

void KPrView::setZoom(KoZoomMode::Mode zoomMode, int zoom)
{
    m_zoom = zoom;
    m_zoomMode = zoomMode;
}

int KPrView::zoom()
{
    return m_zoom;
}

KoZoomMode::Mode KPrView::zoomMode()
{
    return m_zoomMode;
}

void KPrView::restoreZoomConfig()
{
    zoomController()->setZoom(zoomMode(), zoom() / 100.);
    centerPage();
}

void KPrView::replaceActivePage(KoPAPageBase *page, KoPAPageBase *newActivePage)
{
    if (page == activePage()) {
        viewMode()->updateActivePage(newActivePage);
    }
}
