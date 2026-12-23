/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs as Dialogs
import QtQuick.Layouts
import QtCore
import "components"
import "panels"
import org.kde.calligra.gemini
import org.kde.calligra 1.0 as Calligra
import org.kde.kirigami 2.7 as Kirigami
import org.kde.kirigamiaddons.components as Addons
import org.kde.ki18n

Kirigami.Page {
    id: base;
    property string pageName: "MainPage";
    required property WelcomePage application;
    /// Local file, or newfile: or template: url, of the document to open
    property string fileName
    readonly property string documentClass: ApplicationController.documentClass(fileName)
    readonly property bool isPresentation: documentClass === ApplicationController.stageMimeType
    readonly property bool isSpreadsheet: documentClass === ApplicationController.sheetsMimeType
    readonly property DocumentPage documentPage: viewLoader.item as DocumentPage
    readonly property bool loaded: documentPage !== null && documentPage.loaded

    readonly property bool textToolActive: ToolManager.currentToolId === "TextToolFactory_ID";
    // Shapes can have their own tools, for example to edit the points of a path
    readonly property bool shapeToolActive: !["", "TextToolFactory_ID", "PageToolFactory_ID", "KSpreadCellToolId"].includes(ToolManager.currentToolId);

    readonly property bool editing: base.loaded && !base.documentPage.navigateMode
    readonly property bool textFormattingAvailable: base.editing && base.textToolActive && textFormatting.textEditor !== null
    /// Phone layout: read first, then edit with the tools at the bottom
    readonly property bool compact: width < Kirigami.Units.gridUnit * 50
    readonly property bool drawerAvailable: base.compact && (base.textFormattingAvailable || (base.editing && base.shapeToolActive))
    /// Always there when it fits, so that the document does not move when editing starts
    readonly property bool sidebarVisible: base.loaded && !base.compact && !base.isSpreadsheet
    readonly property Component currentPanel: (base.isPresentation ? !base.textToolActive : base.editing && base.shapeToolActive)
        ? shapePanel : formattingPanel

    onDrawerAvailableChanged: {
        if (!drawerAvailable) {
            formattingDrawer.close();
        }
    }

    title: ApplicationController.windowTitle;

    header: FindBar {
        id: findBar;
        visible: false;
        search: documentSearch;
        onCloseRequested: base.closeFind();
    }
    topPadding: 0;
    leftPadding: 0;
    rightPadding: 0;
    // Keep the edited part of the document above the drawer
    bottomPadding: formattingDrawer.opened ? Math.max(0, formattingDrawer.height - (editingToolBar.visible ? editingToolBar.height : 0)) : 0;

    footer: EditingToolBar {
        id: editingToolBar;
        visible: base.drawerAvailable;
        actions: [
            formatAction, boldAction, italicAction, underlineAction, bulletListAction, alignmentAction,
            insertImageAction, fillAction, outlineAction, arrangeAction, deleteAction
        ]
    }

    onBackRequested: event => {
        if (formattingDrawer.opened) {
            event.accepted = true;
            formattingDrawer.close();
            return;
        }
        if (Kirigami.Settings.isMobile && base.editing) {
            event.accepted = true;
            base.documentPage.navigateMode = true;
            return;
        }
        if (ApplicationController.isDocumentModified()) {
            event.accepted = true;
            saveBeforeExitDialog.open();
        }
    }

    // Apply a format change and give the keyboard focus back to the document
    function applyFormat(change) {
        change();
        if (base.documentPage) {
            base.documentPage.canvas.forceActiveFocus();
        }
    }

    function leavePanel(): void {
        formattingDrawer.close();
        base.focusDocument();
    }

    // Type in the document again after using the sidebar, the drawer keeps the focus
    function focusDocument(): void {
        if (!formattingDrawer.visible && base.documentPage) {
            Qt.callLater(base.documentPage.canvas.forceActiveFocus);
        }
    }

    // Ask for a color, then pass it to onAccepted
    function pickColor(title, color, onAccepted) {
        colorDialog.title = title;
        colorDialog.selectedColor = color.valid ? color : "black";
        colorDialog.acceptCallback = onAccepted;
        colorDialog.open();
    }

    function openFind(): void {
        findBar.visible = true;
        findBar.focusSearchField();
    }

    function closeFind(): void {
        findBar.visible = false;
        if (base.documentPage) {
            base.documentPage.canvas.forceActiveFocus();
        }
    }

    function zoomBy(factor) {
        if (base.documentPage) {
            base.documentPage.setZoom(base.documentPage.zoom * factor);
        }
    }

    Shortcut {
        sequences: [StandardKey.ZoomIn, "Ctrl+="]
        onActivated: base.zoomBy(1.25)
    }
    Shortcut {
        sequence: StandardKey.ZoomOut
        onActivated: base.zoomBy(0.8)
    }
    Shortcut {
        sequence: "Ctrl+0"
        enabled: base.documentPage !== null
        onActivated: base.documentPage.setZoom(1)
    }

    // At the top on phones too, the bottom is for the editing tools
    globalToolBarStyle: Kirigami.ApplicationHeaderStyle.ToolBar
    actions: base.compact ? base.compactActions : base.wideActions

    titleDelegate: Kirigami.Heading {
        // Leave room for all the compact actions
        Layout.maximumWidth: base.compact ? base.width - Kirigami.Units.gridUnit * 13 : implicitWidth;
        Layout.minimumWidth: 0;
        maximumLineCount: 1;
        elide: Text.ElideMiddle;
        text: base.title;
    }

    readonly property list<Kirigami.Action> compactActions: [
        pagesAction, undoAction, redoAction, findAction, presentAction, doneAction, moreAction
    ]

    // Only on phones, the sidebar has these otherwise
    readonly property list<Kirigami.Action> quickActions: [
        Kirigami.Action {
            id: formatAction;
            text: KI18n.i18nc("@action:intoolbar", "Format");
            icon.name: base.textToolActive ? "draw-text" : "document-properties";
            displayHint: Kirigami.DisplayHint.IconOnly | Kirigami.DisplayHint.KeepVisible;
            onTriggered: {
                Qt.inputMethod.hide();
                formattingDrawer.open();
            }
        },
        FormatAction {
            id: boldAction;
            text: KI18n.i18nc("@action:intoolbar", "Bold");
            icon.name: "format-text-bold";
            visible: base.textToolActive;
            formatActive: textFormatting.bold;
            onFormatToggled: active => base.applyFormat(() => textFormatting.bold = active);
        },
        FormatAction {
            id: italicAction;
            text: KI18n.i18nc("@action:intoolbar", "Italic");
            icon.name: "format-text-italic";
            visible: base.textToolActive;
            formatActive: textFormatting.italic;
            onFormatToggled: active => base.applyFormat(() => textFormatting.italic = active);
        },
        FormatAction {
            id: underlineAction;
            text: KI18n.i18nc("@action:intoolbar", "Underline");
            icon.name: "format-text-underline";
            visible: base.textToolActive;
            formatActive: textFormatting.underline;
            onFormatToggled: active => base.applyFormat(() => textFormatting.underline = active);
        },
        FormatAction {
            id: bulletListAction;
            text: KI18n.i18nc("@action:intoolbar", "Bullet List");
            icon.name: "format-list-unordered";
            visible: base.textToolActive;
            formatActive: textFormatting.bulletList;
            onFormatToggled: active => base.applyFormat(() => textFormatting.bulletList = active);
        },
        Kirigami.Action {
            id: alignmentAction;
            text: KI18n.i18nc("@action:intoolbar", "Alignment");
            icon.name: ["format-justify-left", "format-justify-center", "format-justify-right", "format-justify-fill"][textFormatting.alignment];
            visible: base.textToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;

            FormatAction {
                text: KI18n.i18nc("@action:inmenu", "Align Left");
                icon.name: "format-justify-left";
                formatActive: textFormatting.alignment === TextFormat.AlignLeft;
                onFormatToggled: base.applyFormat(() => textFormatting.alignment = TextFormat.AlignLeft);
            }
            FormatAction {
                text: KI18n.i18nc("@action:inmenu", "Align Center");
                icon.name: "format-justify-center";
                formatActive: textFormatting.alignment === TextFormat.AlignCenter;
                onFormatToggled: base.applyFormat(() => textFormatting.alignment = TextFormat.AlignCenter);
            }
            FormatAction {
                text: KI18n.i18nc("@action:inmenu", "Align Right");
                icon.name: "format-justify-right";
                formatActive: textFormatting.alignment === TextFormat.AlignRight;
                onFormatToggled: base.applyFormat(() => textFormatting.alignment = TextFormat.AlignRight);
            }
            FormatAction {
                text: KI18n.i18nc("@action:inmenu", "Justify");
                icon.name: "format-justify-fill";
                formatActive: textFormatting.alignment === TextFormat.AlignJustify;
                onFormatToggled: base.applyFormat(() => textFormatting.alignment = TextFormat.AlignJustify);
            }
        },
        Kirigami.Action {
            id: fillAction;
            text: KI18n.i18nc("@action:intoolbar", "Fill");
            icon.name: "format-fill-color";
            visible: base.shapeToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;

            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Fill Color…");
                icon.name: "color-picker";
                onTriggered: base.pickColor(KI18n.i18nc("@title:window", "Fill Color"), shapeFormat.fillColor, color => shapeFormat.fillColor = color);
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "No Fill");
                enabled: shapeFormat.fillColor.valid;
                onTriggered: shapeFormat.removeFill();
            }
        },
        Kirigami.Action {
            id: outlineAction;
            text: KI18n.i18nc("@action:intoolbar", "Outline");
            icon.name: "draw-line";
            visible: base.shapeToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;

            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Outline Color…");
                icon.name: "color-picker";
                onTriggered: base.pickColor(KI18n.i18nc("@title:window", "Outline Color"), shapeFormat.strokeColor, color => shapeFormat.strokeColor = color);
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "No Outline");
                enabled: shapeFormat.strokeColor.valid;
                onTriggered: shapeFormat.removeStroke();
            }
        },
        Kirigami.Action {
            id: arrangeAction;
            text: KI18n.i18nc("@action:intoolbar", "Arrange");
            icon.name: "object-order-front";
            visible: base.shapeToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;

            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Bring to Front");
                icon.name: "object-order-front";
                onTriggered: shapeFormat.bringToFront();
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Raise");
                icon.name: "object-order-raise";
                onTriggered: shapeFormat.raise();
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Lower");
                icon.name: "object-order-lower";
                onTriggered: shapeFormat.lower();
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Send to Back");
                icon.name: "object-order-back";
                onTriggered: shapeFormat.sendToBack();
            }
        }
    ]

    readonly property list<Kirigami.Action> wideActions: [
        Kirigami.Action {
            id: pagesAction;
            text: base.isPresentation
                ? KI18n.i18nc("@action:intoolbar", "Slides")
                : KI18n.i18nc("@action:intoolbar", "Pages");
            icon.name: base.documentPage?.thumbnailDrawer?.visible
                ? "sidebar-collapse-left-symbolic"
                : "sidebar-expand-left-symbolic";
            displayHint: Kirigami.DisplayHint.IconOnly;
            visible: base.compact && base.loaded && !base.editing && base.documentPage.thumbnailDrawer !== null;
            onTriggered: {
                const drawer = base.documentPage.thumbnailDrawer;
                if (drawer.visible) {
                    drawer.close();
                } else {
                    drawer.open();
                }
            }
        },
        Kirigami.Action {
            id: saveAction;
            text: KI18n.i18nc("@action:intoolbar", "Save");
            icon.name: "document-save";
            onTriggered: {
                base.application.saveDocument(null);
            }
        },
        Kirigami.Action {
            id: undoAction;
            text: KI18n.i18nc("@action:intoolbar", "Undo");
            icon.name: "edit-undo";
            enabled: ApplicationController.canUndo;
            visible: !base.compact || base.editing;
            displayHint: Kirigami.DisplayHint.IconOnly | (base.compact ? Kirigami.DisplayHint.KeepVisible : 0);
            onTriggered: {
                ApplicationController.undo();
            }
        },
        Kirigami.Action {
            id: redoAction;
            text: KI18n.i18nc("@action:intoolbar", "Redo");
            icon.name: "edit-redo";
            enabled: ApplicationController.canRedo;
            visible: !base.compact || base.editing;
            displayHint: Kirigami.DisplayHint.IconOnly | (base.compact ? Kirigami.DisplayHint.KeepVisible : 0);
            onTriggered: {
                ApplicationController.redo();
            }
        },
        Kirigami.Action {
            id: editAction;
            text: KI18n.i18nc("@action:intoolbar Start editing the document", "Edit");
            // For the floating button, which only shows the icon
            tooltip: text;
            icon.name: "document-edit-symbolic";
            visible: base.loaded && !base.editing;
            onTriggered: base.documentPage.startEditing();
        },
        Kirigami.Action {
            id: doneAction;
            text: KI18n.i18nc("@action:intoolbar Stop editing the document", "Done");
            icon.name: "dialog-ok";
            visible: base.editing;
            displayHint: base.compact ? Kirigami.DisplayHint.KeepVisible | Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.NoPreference;
            onTriggered: {
                base.documentPage.navigateMode = true;
            }
        },

        // Everything else about shapes and text is in the sidebar
        Kirigami.Action {
            separator: true;
            visible: base.editing && base.shapeToolActive;
        },
        Kirigami.Action {
            id: insertImageAction;
            text: KI18n.i18nc("@action:intoolbar", "Insert Image…");
            icon.name: "insert-image";
            visible: base.editing && base.shapeToolActive && shapeFormat.canInsertImage;
            displayHint: base.compact ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.NoPreference;
            onTriggered: {
                insertImageDialog.open();
            }
        },
        Kirigami.Action {
            id: deleteAction;
            text: KI18n.i18nc("@action:intoolbar", "Delete");
            icon.name: "edit-delete";
            visible: base.editing && base.shapeToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                shapeFormat.deleteSelection();
            }
        },

        Kirigami.Action {
            separator: true;
        },
        Kirigami.Action {
            id: zoomAction;
            text: base.documentPage ? KI18n.i18nc("@action:intoolbar %1 is the zoom level", "%1%", Math.round(base.documentPage.zoom * 100)) : "";
            tooltip: KI18n.i18nc("@info:tooltip", "Zoom");
            icon.name: "zoom";
            visible: base.documentPage !== null;

            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Zoom In");
                icon.name: "zoom-in";
                enabled: base.documentPage !== null && base.documentPage.zoom < base.documentPage.maximumZoom;
                onTriggered: base.zoomBy(1.25);
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Zoom Out");
                icon.name: "zoom-out";
                enabled: base.documentPage !== null && base.documentPage.zoom > base.documentPage.minimumZoom;
                onTriggered: base.zoomBy(0.8);
            }
            Kirigami.Action {
                separator: true;
            }
            Kirigami.Action {
                text: KI18n.i18nc("@action:inmenu", "Actual Size");
                icon.name: "zoom-original";
                onTriggered: base.documentPage.setZoom(1);
            }
            Kirigami.Action {
                text: base.isPresentation
                    ? KI18n.i18nc("@action:inmenu", "Fit Slide")
                    : KI18n.i18nc("@action:inmenu", "Fit Width");
                icon.name: base.isPresentation ? "zoom-fit-best" : "zoom-fit-width";
                checkable: true;
                checked: base.documentPage ? base.documentPage.zoomFits : false;
                onTriggered: {
                    base.documentPage.zoomToFit();
                    checked = Qt.binding(() => base.documentPage ? base.documentPage.zoomFits : false);
                }
            }
        },
        Kirigami.Action {
            id: presentAction;
            text: KI18n.i18nc("@action:intoolbar", "Present");
            icon.name: "view-presentation";
            visible: base.isPresentation && !(base.compact && base.editing);
            displayHint: base.compact ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.NoPreference;
            onTriggered: {
                base.application.pageStack.layers.push(presentationDJMode);
                // With an external screen the slides are shown there (see PresentationDJMode),
                // and this window becomes the full screen presenter console.
                if(Application.screens.length > 1) {
                    base.application.showFullScreen();
                }
            }
        },

        Kirigami.Action {
            id: saveAsAction;
            text: KI18n.i18nc("@action:inmenu", "Save As…");
            icon.name: "document-save-as";
            shortcut: StandardKey.SaveAs;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: {
                base.application.saveDocumentAs();
            }
        },
        Kirigami.Action {
            id: exportAction;
            text: KI18n.i18nc("@action:inmenu", "Export as PDF…");
            icon.name: "application-pdf";
            visible: !base.isSpreadsheet;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: {
                base.application.exportToPdf();
            }
        },
        Kirigami.Action {
            separator: true;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        },

        // Not implemented yet
        Kirigami.Action {
            text: KI18n.i18nc("@action:inmenu", "Help");
            icon.name: "help-contents";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        },
        Kirigami.Action {
            id: findAction;
            text: KI18n.i18nc("@action:inmenu", "Find…");
            icon.name: "edit-find";
            enabled: base.documentPage !== null && !base.isSpreadsheet;
            visible: !base.compact || (!base.editing && !base.isSpreadsheet);
            displayHint: base.compact ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.AlwaysHide;
            onTriggered: base.openFind();
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:inmenu", "Check Spelling");
            icon.name: "tools-check-spelling";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        }
    ]

    Kirigami.Action {
        id: moreAction;
        text: KI18n.i18nc("@action:intoolbar", "More");
        icon.name: "overflow-menu-symbolic";
        displayHint: Kirigami.DisplayHint.KeepVisible | Kirigami.DisplayHint.IconOnly;
        onTriggered: {
            formattingDrawer.close();
            documentMenu.popup();
        }
    }
    Addons.ConvergentContextMenu {
        id: documentMenu;
        displayMode: Addons.ConvergentContextMenu.BottomDrawer;
        actions: [saveAction, saveAsAction, exportAction, zoomAction]
        headerContentItem: Kirigami.Heading {
            level: 2;
            text: base.title;
            elide: Text.ElideMiddle;
        }
    }
    ShapeFormat {
        id: shapeFormat;
    }
    DocumentSearch {
        id: documentSearch;
        document: base.documentPage ? base.documentPage.document.document : null;
        onSlideRequested: index => {
            const stagePage = base.documentPage as StageDocumentPage;
            if (stagePage) {
                stagePage.goToSlide(index);
            }
        }
    }
    Shortcut {
        sequence: StandardKey.Find;
        enabled: base.documentPage !== null && !base.isSpreadsheet;
        onActivated: base.openFind();
    }
    Shortcut {
        sequence: StandardKey.FindNext;
        enabled: findBar.visible;
        onActivated: documentSearch.findNext();
    }
    Shortcut {
        sequence: StandardKey.FindPrevious;
        enabled: findBar.visible;
        onActivated: documentSearch.findPrevious();
    }
    Dialogs.ColorDialog {
        id: colorDialog;
        property var acceptCallback;
        onAccepted: acceptCallback(selectedColor);
    }
    Dialogs.FileDialog {
        id: insertImageDialog;
        title: KI18n.i18nc("@title:window", "Insert Image");
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation);
        nameFilters: [KI18n.i18nc("@item:inlistbox file dialog filter", "Images (*.png *.jpg *.jpeg *.gif *.bmp *.svg *.webp)")];
        onAccepted: shapeFormat.insertImage(selectedFile);
    }
    TextFormat {
        id: textFormatting;
        textEditor: base.documentPage ? base.documentPage.textEditor : null;
    }
    Loader {
        id: viewLoader;
        anchors {
            top: parent.top
            left: parent.left
            right: formattingSeparator.left
            bottom: parent.bottom
        }
        // Loading blocks the event loop, so only start once the page and its placeholder are shown
        active: false;
        sourceComponent: base.isPresentation ? stageView : base.isSpreadsheet ? sheetsView : wordsView;
        // Set once the page exists, so the Connections below see a failure
        onLoaded: base.documentPage.document.source = ApplicationController.documentUrl(base.fileName);
    }
    Connections {
        target: base.Window.window;
        enabled: !viewLoader.active && base.QQC2.StackView.status === QQC2.StackView.Active;
        function onFrameSwapped(): void {
            viewLoader.active = true;
        }
    }
    Rectangle {
        anchors.fill: parent;
        visible: !base.loaded;
        color: Kirigami.Theme.backgroundColor;

        Kirigami.LoadingPlaceholder {
            anchors.centerIn: parent;
            text: KI18n.i18nc("@info:placeholder", "Loading document…");
        }
    }
    Connections {
        target: base.documentPage;
        function onLoadingFailed(message: string): void {
            const fileName = base.fileName;
            // Leave the document page once its loading code has returned
            Qt.callLater(() => {
                base.application.showOpenError(fileName, message);
                base.application.pageStack.layers.pop();
            });
        }
    }
    Component { id: stageView; StageDocumentPage {} }
    Component { id: sheetsView; SheetsDocumentPage {} }
    Component { id: wordsView; WordsDocumentPage {} }

    onLoadedChanged: {
        // New documents and templates are not files to come back to
        if (loaded && ApplicationController.fileExists(fileName)) {
            RecentFileManager.addRecent(fileName);
        }
    }
    Component {
        id: presentationDJMode
        PresentationDJMode {
            contentsModel: presentationModel
            onCloseRequested: base.application.pageStack.layers.pop()
            QQC2.StackView.onRemoved: {
                if (base.application.visibility === Window.FullScreen) {
                    base.application.showMaximized();
                }
            }
        }
    }

    Calligra.ContentsModel {
        id: presentationModel
        document: base.documentPage ? base.documentPage.document : null;
        thumbnailSize: Qt.size(base.width, base.height);
    }

    Kirigami.Separator {
        id: formattingSeparator

        anchors {
            top: formattingSidebar.top
            right: formattingSidebar.left
            bottom: formattingSidebar.bottom
        }
        visible: formattingSidebar.visible
        width: visible ? implicitWidth : 0
    }

    Rectangle {
        id: formattingSidebar

        anchors {
            top: parent.top
            right: parent.right
            bottom: parent.bottom
        }
        visible: base.sidebarVisible
        width: visible ? Kirigami.Units.gridUnit * 16 : 0
        color: Kirigami.Theme.backgroundColor

        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Loader {
                Layout.fillWidth: true
                Layout.margins: Kirigami.Units.largeSpacing
                Layout.minimumHeight: Kirigami.Units.gridUnit * 2
                sourceComponent: sidebarPanel.item?.headerComponent ?? null
            }

            Kirigami.Separator {
                Layout.fillWidth: true
            }

            Loader {
                id: sidebarPanel

                Layout.fillWidth: true
                Layout.fillHeight: true
                active: base.sidebarVisible
                enabled: base.editing
                sourceComponent: base.currentPanel
            }
        }
    }

    Addons.FloatingButton {
        anchors {
            right: parent.right
            bottom: parent.bottom
            bottomMargin: base.documentPage?.footerHeight ?? 0
        }
        margins: Kirigami.Units.gridUnit
        visible: base.compact && base.loaded && !base.editing
        action: editAction
    }

    Addons.BottomDrawer {
        id: formattingDrawer

        parent: QQC2.Overlay.overlay
        focus: true
        // The document stays usable, to change what is selected
        modal: false
        dim: false
        closePolicy: QQC2.Popup.CloseOnEscape
        // Leave at least half of the window to the document
        height: Math.min(contentItem.implicitHeight, Math.round(base.Window.height * 0.5))

        onClosed: {
            if (base.editing) {
                base.documentPage.canvas.forceActiveFocus();
            }
        }

        headerContentItem: Loader {
            active: drawerPanel.status === Loader.Ready
            sourceComponent: active ? drawerPanel.item?.headerComponent ?? null : null
        }

        Loader {
            id: drawerPanel

            active: formattingDrawer.visible
            sourceComponent: base.currentPanel

            // Shortcuts outside of the drawer do not get the back key while it has focus
            Shortcut {
                sequence: "Back"
                onActivated: formattingDrawer.close()
            }
        }
    }

    Component {
        id: formattingPanel

        TextFormattingPanel {
            format: textFormatting
            document: base.documentPage ? base.documentPage.document.document : null
            onCloseRequested: base.leavePanel()
            onApplied: base.focusDocument()
        }
    }

    Component {
        id: shapePanel

        ShapeFormattingPanel {
            format: shapeFormat
            onApplied: base.focusDocument()
        }
    }

    Addons.MessageDialog {
        id: saveBeforeExitDialog
        parent: QQC2.Overlay.overlay
        dialogType: Addons.MessageDialog.Warning
        title: KI18n.i18nc("@title:window", "Save Changes")
        subtitle: KI18n.i18nc("@info", "The document was modified. Do you want to save it before closing?")
        standardButtons: QQC2.Dialog.Save | QQC2.Dialog.Discard | QQC2.Dialog.Cancel

        onAccepted: base.application.saveDocument(() => base.application.pageStack.layers.pop())
        onDiscarded: {
            ApplicationController.discardChanges()
            saveBeforeExitDialog.close()
            base.application.pageStack.layers.pop()
        }
    }
}
