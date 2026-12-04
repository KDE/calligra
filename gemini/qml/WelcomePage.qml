/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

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
    readonly property bool wideMode: width >= Kirigami.Units.gridUnit * 50
    readonly property Component initialWelcomePage: RecentFileManager.size() > 0 ? welcomePageRecent : welcomePageFilebrowser

    title: ApplicationController.windowTitle
    width: Kirigami.Units.gridUnit * 60
    height: Kirigami.Units.gridUnit * 40
    minimumWidth: Kirigami.Units.gridUnit * (Kirigami.Settings.isMobile ? 10 : 20)
    minimumHeight: Kirigami.Settings.isMobile ? 0 : Kirigami.Units.gridUnit * 20

    onClosing: close => {
        if (!closeConfirmed && ApplicationController.isDocumentModified()) {
            close.accepted = false;
            saveBeforeQuitDialog.open();
        }
    }
    pageStack.initialPage: base.initialWelcomePage
    pageStack.defaultColumnWidth: base.pageStack.width
    pageStack.globalToolBar.canContainHandles: true
    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.Auto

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
        base.pageStack.layers.push(mainPage, { fileName: fileName });
    }

    contextDrawer: Kirigami.ContextDrawer {
        id: contextDrawer
    }

    Connections {
        target: base.pageStack.layers
        function onDepthChanged() {
            if (base.pageStack.layers.depth > 1) {
                base.contextDrawer.drawerOpen = false
            }
        }
    }

    globalDrawer: Kirigami.GlobalDrawer {
        id: drawer
        property Component selectedPage: base.initialWelcomePage

        enabled: base.pageStack.layers.depth <= 1
        modal: !base.wideMode || !enabled
        onModalChanged: drawerOpen = !modal

        handleClosedIcon.name: "open-menu-symbolic"
        handleOpenIcon.name: "sidebar-collapse"
        handleVisible: enabled
        preferredSize: Kirigami.Units.gridUnit * 14
        interactiveResizeEnabled: enabled && !modal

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
            required property Component page

            checkable: true
            checked: drawer.selectedPage === page
            padding: Kirigami.Units.largeSpacing
            Layout.fillWidth: true
            QQC2.ButtonGroup.group: placeGroup
            onClicked: {
                if (drawer.selectedPage !== page || base.pageStack.depth > 1) {
                    base.pageStack.clear()
                    base.pageStack.push(page)
                    drawer.selectedPage = page
                }
                if (drawer.modal) {
                    drawer.close()
                }
            }
            Keys.onDownPressed: nextItemInFocusChain().forceActiveFocus(Qt.TabFocusReason)
            Keys.onUpPressed: nextItemInFocusChain(false).forceActiveFocus(Qt.TabFocusReason)
            Accessible.role: Accessible.MenuItem
        }

        QQC2.ScrollView {
            id: scrollView

            Layout.fillHeight: true
            Layout.fillWidth: true
            contentWidth: availableWidth
            Accessible.role: Accessible.MenuBar

            ColumnLayout {
                spacing: 1
                width: scrollView.contentWidth

                QQC2.ButtonGroup {
                    id: placeGroup
                }

                PlaceHeading {
                    text: KI18n.i18nc("@title:group", "Open")
                }
                PlaceItem {
                    page: welcomePageRecent
                    text: KI18n.i18nc("@action:button", "Recent Documents")
                    icon.name: "document-open-recent"
                }
                PlaceItem {
                    page: welcomePageFilebrowser
                    text: KI18n.i18nc("@action:button", "Library")
                    icon.name: "folder-documents"
                }
                PlaceHeading {
                    text: KI18n.i18nc("@title:group", "Create New")
                }
                PlaceItem {
                    page: welcomePageWords
                    text: KI18n.i18nc("@action:button", "Document")
                    icon.name: "x-office-document"
                }
                PlaceItem {
                    page: welcomePageStage
                    text: KI18n.i18nc("@action:button", "Presentation")
                    icon.name: "x-office-presentation"
                }
                PlaceItem {
                    page: welcomePageSheets
                    text: KI18n.i18nc("@action:button", "Spreadsheet")
                    icon.name: "x-office-spreadsheet"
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
        id: welcomePageSheets
        WelcomePageSheets {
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
}
