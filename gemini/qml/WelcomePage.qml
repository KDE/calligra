/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import QtQuick.Dialogs as Dialogs
import QtCore
import org.kde.calligra.gemini
import org.kde.kirigami 2.1 as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import "welcomepages"
import "components"
import org.kde.ki18n

Kirigami.ApplicationWindow {
    id: base;

    // Set once the user has decided what to do with unsaved changes, so the window can close.
    property bool closeConfirmed: false

    title: ApplicationController.windowTitle
    width: Kirigami.Units.gridUnit * 60
    height: Kirigami.Units.gridUnit * 40
    minimumWidth: Kirigami.Units.gridUnit * 20
    minimumHeight: Kirigami.Units.gridUnit * 20

    onClosing: close => {
        if (!closeConfirmed && ApplicationController.isDocumentModified()) {
            close.accepted = false;
            saveBeforeQuitDialog.open();
        }
    }
    onWidthChanged: drawer.modal = width < Kirigami.Units.gridUnit * 20

    pageStack.initialPage: welcomePageFilebrowser;
    pageStack.defaultColumnWidth: pageStack.width
    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.Auto
    Component.onCompleted: {
        if(RecentFileManager.size() > 0) {
            pageStack.replace(welcomePageRecent);
        }
    }

    function openFileDialog(): void {
        openDialog.open();
    }

    /**
     * Save the current document, asking for a file name if it does not have one yet.
     * onSaved is called once the document was saved.
     */
    function saveDocument(onSaved: var): void {
        if (ApplicationController.hasFileName()) {
            if (ApplicationController.save()) {
                if (onSaved) {
                    onSaved();
                }
            } else {
                showPassiveNotification(KI18n.i18nc("@info", "Could not save the document."));
            }
        } else {
            openSaveAsDialog(onSaved);
        }
    }

    function saveDocumentAs(): void {
        openSaveAsDialog(null);
    }

    function openSaveAsDialog(onSaved: var): void {
        saveAsDialog.onSaved = onSaved ? onSaved : null;
        saveAsDialog.nameFilters = ApplicationController.saveFileNameFilters();
        saveAsDialog.selectedFile = ApplicationController.suggestedFileUrl("");
        saveAsDialog.open();
    }

    function exportToPdf(): void {
        exportPdfDialog.selectedFile = ApplicationController.suggestedFileUrl("pdf");
        exportPdfDialog.open();
    }

    function showOpenError(fileName: string, message: string): void {
        openErrorDialog.fileName = fileName;
        openErrorDialog.subtitle = message.length > 0 ? message : KI18n.i18nc("@info", "The document is damaged or in an unsupported format.");
        openErrorDialog.open();
    }

    function openFile(fileName: string): void {
        const error = ApplicationController.checkFileCanBeOpened(fileName);
        if (error.length > 0) {
            showOpenError(fileName, error);
            return;
        }
        baseLoadingDialog.open();
        loadInitiator.fileName = fileName;
        loadInitiator.start();
    }
    Timer {
        id: loadInitiator
        running: false; repeat: false; interval: 1
        property string fileName
        onTriggered: {
            pageStack.layers.push(mainPage);
            Settings.currentFile = "";
            Settings.currentFile = fileName;
            pageStack.layers.currentItem.openFileReal(fileName);
            RecentFileManager.addRecent(fileName);
        }
    }

    contextDrawer: Kirigami.ContextDrawer {
        id: contextDrawer
    }

    Connections {
        target: pageStack.layers
        function onDepthChanged() {
            if (pageStack.layers.depth === 1) {
                base.globalDrawer.drawerOpen = !base.globalDrawer.modal
            } else {
                base.globalDrawer.drawerOpen = false
                base.contextDrawer.drawerOpen = false
            }
        }
    }

    globalDrawer: Kirigami.GlobalDrawer {
        id: drawer
        // Autohiding behavior
        onModalChanged: drawerOpen = !modal

        leftPadding: 0
        rightPadding: 0
        topPadding: 0
        bottomPadding: 0

        header: Kirigami.AbstractApplicationHeader {
            topPadding: Kirigami.Units.smallSpacing;
            bottomPadding: Kirigami.Units.smallSpacing;
            leftPadding: Kirigami.Units.largeSpacing
            rightPadding: Kirigami.Units.largeSpacing
            Kirigami.Heading {
                level: 1
                text: KI18n.i18nc("@title", "Calligra Gemini")
            }
        }

        component PlaceHeading : Kirigami.Heading {
            topPadding: Kirigami.Units.largeSpacing
            leftPadding: Kirigami.Units.largeSpacing
            Layout.fillWidth: true
            level: 6
            opacity: 0.7
        }

        component PlaceItem : Delegates.RoundedItemDelegate {
            checkable: true
            Layout.fillWidth: true
            Keys.onDownPressed: nextItemInFocusChain().forceActiveFocus(Qt.TabFocusReason)
            Keys.onUpPressed: nextItemInFocusChain(false).forceActiveFocus(Qt.TabFocusReason)
            Accessible.role: Accessible.MenuItem
        }

        // Place
        QQC2.ScrollView {
            id: scrollView
            Layout.topMargin: -Kirigami.Units.smallSpacing;
            Layout.bottomMargin: -Kirigami.Units.smallSpacing;
            Layout.fillHeight: true
            Layout.fillWidth: true

            Accessible.role: Accessible.MenuBar

            ColumnLayout {
                id: placeColumn
                spacing: 1
                width: scrollView.width

                QQC2.ButtonGroup {
                    id: placeGroup
                }

                PlaceHeading {
                    text: KI18n.i18nc("@title:group", "Open")
                }
                PlaceItem {
                    id: recentDocumentsItem
                    text: KI18n.i18nc("@action:button", "Recent Documents")
                    icon.name: "document-open-recent"
                    onToggled: if(checked) { pageStack.replace(welcomePageRecent) }
                    QQC2.ButtonGroup.group: placeGroup
                    checked: true
                }
                PlaceItem {
                    id: libraryItem
                    text: KI18n.i18nc("@action:button", "Library")
                    icon.name: "folder-documents"
                    onToggled: if(checked) { pageStack.replace(welcomePageFilebrowser) }
                    QQC2.ButtonGroup.group: placeGroup
                }
                PlaceHeading {
                    text: KI18n.i18nc("@title:group", "Create New")
                }
                PlaceItem {
                    id: documentItem
                    text: KI18n.i18nc("@action:button", "Document")
                    icon.name: "x-office-document"
                    onToggled: if(checked) { pageStack.replace(welcomePageWords) }
                    QQC2.ButtonGroup.group: placeGroup
                }
                PlaceItem {
                    id: presentationItem
                    text: KI18n.i18nc("@action:button", "Presentation")
                    icon.name: "x-office-presentation"
                    onToggled: if(checked) { pageStack.replace(welcomePageStage) }
                    QQC2.ButtonGroup.group: placeGroup
                }
            }
        }
    }

    Component { id: mainPage; MainPage { application: base } }
    Component {
        id: welcomePageFilebrowser
        WelcomePageFilebrowser {
            onOpenFileRequested: base.openFileDialog()
            onFileSelected: fileName => base.openFile(fileName)
        }
    }
    Component {
        id: welcomePageRecent
        WelcomePageRecent {
            onOpenFileRequested: base.openFileDialog()
            onFileSelected: fileName => base.openFile(fileName)
        }
    }
    Component {
        id: welcomePageStage
        WelcomePageStage {
            onFileSelected: fileName => base.openFile(fileName)
        }
    }
    Component {
        id: welcomePageWords
        WelcomePageWords {
            onFileSelected: fileName => base.openFile(fileName)
            onCustomDocumentRequested: base.pageStack.push(customDocWords)
        }
    }
    Component {
        id: customDocWords
        CustomDocWords {
            onCreateRequested: url => base.openFile(url)
        }
    }

    Dialogs.FileDialog {
        id: openDialog
        title: KI18n.i18nc("@title:window", "Open Document")
        fileMode: Dialogs.FileDialog.OpenFile
        nameFilters: ApplicationController.openFileNameFilters
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: base.openFile(ApplicationController.urlToLocalFile(selectedFile))
    }

    Dialogs.FileDialog {
        id: saveAsDialog
        property var onSaved: null
        title: KI18n.i18nc("@title:window", "Save Document")
        fileMode: Dialogs.FileDialog.SaveFile
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: {
            if (ApplicationController.saveAs(selectedFile)) {
                if (onSaved) {
                    onSaved();
                }
            } else {
                base.showPassiveNotification(KI18n.i18nc("@info", "Could not save the document."));
            }
            onSaved = null;
        }
        onRejected: onSaved = null
    }

    Dialogs.FileDialog {
        id: exportPdfDialog
        title: KI18n.i18nc("@title:window", "Export as PDF")
        fileMode: Dialogs.FileDialog.SaveFile
        defaultSuffix: "pdf"
        nameFilters: [KI18n.i18nc("@item:inlistbox file dialog filter", "PDF Documents (*.pdf)")]
        onAccepted: {
            if (ApplicationController.exportToPdf(selectedFile)) {
                base.showPassiveNotification(KI18n.i18nc("@info", "Exported to %1", ApplicationController.urlToLocalFile(selectedFile)));
            } else {
                base.showPassiveNotification(KI18n.i18nc("@info", "Could not export the document."));
            }
        }
    }

    Kirigami.PromptDialog {
        id: openErrorDialog
        property string fileName
        readonly property bool missing: fileName.length > 0 && !fileName.includes(":") && !ApplicationController.fileExists(fileName)

        title: KI18n.i18nc("@title:dialog %1 is a file name", "Could Not Open “%1”", fileName.substring(fileName.lastIndexOf("/") + 1))
        standardButtons: Kirigami.Dialog.Ok
        customFooterActions: Kirigami.Action {
            text: KI18n.i18nc("@action:button", "Remove from Recent Documents")
            icon.name: "edit-delete-remove"
            visible: openErrorDialog.missing
            onTriggered: {
                RecentFileManager.removeRecent(openErrorDialog.fileName);
                openErrorDialog.close();
            }
        }
    }

    QQC2.Dialog {
        id: saveBeforeQuitDialog
        parent: QQC2.Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: KI18n.i18nc("@title:window", "Save Changes")
        standardButtons: QQC2.Dialog.Save | QQC2.Dialog.Discard | QQC2.Dialog.Cancel

        contentItem: QQC2.Label {
            text: KI18n.i18nc("@info", "The document was modified. Do you want to save it before closing?")
            wrapMode: Text.WordWrap
        }

        onAccepted: base.saveDocument(() => {
            base.closeConfirmed = true;
            base.close();
        })
        onDiscarded: {
            ApplicationController.discardChanges();
            base.closeConfirmed = true;
            base.close();
        }
    }

    // This component is used to get around the fact that MainPage takes a very long time to initialise in some cases
    QQC2.Dialog {
        id: baseLoadingDialog
        parent: QQC2.Overlay.overlay
        anchors.centerIn: parent
        title: KI18n.i18nc("@title:window", "Loading Document")
        modal: true
        closePolicy: QQC2.Popup.NoAutoClose

        contentItem: QQC2.ProgressBar {
            indeterminate: true
            Accessible.name: baseLoadingDialog.title
        }

        function hideMe() {
            loadingTimer.restart()
        }

        Timer {
            id: loadingTimer
            interval: 500
            onTriggered: baseLoadingDialog.close()
        }
    }
}
