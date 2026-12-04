/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs as Dialogs
import QtCore
import "components"
import "panels"
import org.kde.calligra.gemini
import org.kde.calligra 1.0 as Calligra
import org.kde.kirigami 2.7 as Kirigami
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
    readonly property bool imageToolActive: ToolManager.currentToolId === "InteractionTool";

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
    bottomPadding: 0;

    onBackRequested: event => {
        base.closeToolbarMenus();
        if (ApplicationController.isDocumentModified()) {
            event.accepted = true;
            saveBeforeExitDialog.open();
        }
    }

    // Apply a format change and give the keyboard focus back to the document
    function applyFormat(change) {
        base.closeToolbarMenus();
        change();
        if (base.documentPage) {
            base.documentPage.canvas.forceActiveFocus();
        }
    }

    // Ask for a color, then pass it to onAccepted
    function pickColor(title, color, onAccepted) {
        base.closeToolbarMenus();
        colorDialog.title = title;
        colorDialog.selectedColor = color.valid ? color : "black";
        colorDialog.acceptCallback = onAccepted;
        colorDialog.open();
    }

    function openFind(): void {
        base.closeToolbarMenus();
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

    function closeToolbarMenus(): void {
        textStylePopup.close();
        imageToolsPopup.close();
    }

    actions: [
        Kirigami.Action {
            text: base.isPresentation
                ? KI18n.i18nc("@action:intoolbar", "Slides")
                : KI18n.i18nc("@action:intoolbar", "Pages");
            icon.name: base.documentPage?.thumbnailDrawer?.visible
                ? "sidebar-collapse-left-symbolic"
                : "sidebar-expand-left-symbolic";
            displayHint: Kirigami.DisplayHint.IconOnly;
            visible: Kirigami.Settings.isMobile && base.loaded && base.documentPage.compactLayout && base.documentPage.thumbnailDrawer !== null;
            onTriggered: {
                base.closeToolbarMenus();
                const drawer = base.documentPage.thumbnailDrawer;
                if (drawer.visible) {
                    drawer.close();
                } else {
                    drawer.open();
                }
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Save");
            icon.name: "document-save";
            onTriggered: {
                base.closeToolbarMenus();
                base.application.saveDocument(null);
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Undo");
            icon.name: "edit-undo";
            enabled: ApplicationController.canUndo;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                base.closeToolbarMenus();
                ApplicationController.undo();
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Redo");
            icon.name: "edit-redo";
            enabled: ApplicationController.canRedo;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                base.closeToolbarMenus();
                ApplicationController.redo();
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar Stop editing the document", "Done");
            icon.name: "dialog-ok";
            visible: base.documentPage ? !base.documentPage.navigateMode : false;
            onTriggered: {
                base.closeToolbarMenus();
                base.documentPage.navigateMode = true;
            }
        },

        // Text tool
        Kirigami.Action {
            separator: true;
            visible: base.textToolActive;
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Text Style");
            icon.name: "draw-text";
            visible: base.textToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                base.closeToolbarMenus();
                textStylePopup.open();
            }
        },
        Kirigami.Action {
            visible: base.textToolActive;
            displayComponent: QQC2.Label {
                text: textFormatting.fontFamily.length > 0 ? KI18n.i18nc("@info:status font family and point size", "%1 %2", textFormatting.fontFamily, textFormatting.fontSize) : "";
            }
        },
        FormatAction {
            text: KI18n.i18nc("@action:intoolbar", "Bold");
            icon.name: "format-text-bold";
            visible: base.textToolActive;
            formatActive: textFormatting.bold;
            onFormatToggled: active => base.applyFormat(() => textFormatting.bold = active);
        },
        FormatAction {
            text: KI18n.i18nc("@action:intoolbar", "Italic");
            icon.name: "format-text-italic";
            visible: base.textToolActive;
            formatActive: textFormatting.italic;
            onFormatToggled: active => base.applyFormat(() => textFormatting.italic = active);
        },
        FormatAction {
            text: KI18n.i18nc("@action:intoolbar", "Underline");
            icon.name: "format-text-underline";
            visible: base.textToolActive;
            formatActive: textFormatting.underline;
            onFormatToggled: active => base.applyFormat(() => textFormatting.underline = active);
        },
        FormatAction {
            text: KI18n.i18nc("@action:intoolbar", "Bullet List");
            icon.name: "format-list-unordered";
            visible: base.textToolActive;
            formatActive: textFormatting.bulletList;
            onFormatToggled: active => base.applyFormat(() => textFormatting.bulletList = active);
        },
        Kirigami.Action {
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

        // Image tool
        Kirigami.Action {
            separator: true;
            visible: base.imageToolActive;
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Insert Image…");
            icon.name: "insert-image";
            visible: base.imageToolActive && shapeFormat.canInsertImage;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                base.closeToolbarMenus();
                insertImageDialog.open();
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Fill");
            icon.name: "format-fill-color";
            visible: base.imageToolActive;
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
            text: KI18n.i18nc("@action:intoolbar", "Outline");
            icon.name: "draw-line";
            visible: base.imageToolActive;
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
        FormatAction {
            text: KI18n.i18nc("@action:intoolbar", "Shadow");
            icon.name: "";
            // No shadow icon in Breeze
            displayHint: Kirigami.DisplayHint.NoPreference;
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            formatActive: shapeFormat.shadow;
            onFormatToggled: active => shapeFormat.shadow = active;
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Arrange");
            icon.name: "object-order-front";
            visible: base.imageToolActive;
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
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Opacity");
            icon.name: "edit-opacity";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                base.closeToolbarMenus();
                imageToolsPopup.open();
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Delete");
            icon.name: "edit-delete";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                base.closeToolbarMenus();
                shapeFormat.deleteSelection();
            }
        },

        Kirigami.Action {
            separator: true;
        },
        Kirigami.Action {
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
            text: KI18n.i18nc("@action:intoolbar", "Present");
            icon.name: "view-presentation";
            visible: base.isPresentation;
            onTriggered: {
                base.closeToolbarMenus();
                base.application.pageStack.layers.push(presentationDJMode);
                // With an external screen the slides are shown there (see PresentationDJMode),
                // and this window becomes the full screen presenter console.
                if(Application.screens.length > 1) {
                    base.application.showFullScreen();
                }
            }
        },

        Kirigami.Action {
            text: KI18n.i18nc("@action:inmenu", "Save As…");
            icon.name: "document-save-as";
            shortcut: StandardKey.SaveAs;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: {
                base.closeToolbarMenus();
                base.application.saveDocumentAs();
            }
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:inmenu", "Export as PDF…");
            icon.name: "application-pdf";
            visible: !base.isSpreadsheet;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: {
                base.closeToolbarMenus();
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
            text: KI18n.i18nc("@action:inmenu", "Find…");
            icon.name: "edit-find";
            enabled: base.documentPage !== null && !base.isSpreadsheet;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: base.openFind();
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:inmenu", "Check Spelling");
            icon.name: "tools-check-spelling";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        }
    ]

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
        anchors.fill: parent;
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
        function onCanvasInteractionStarted(): void {
            base.closeToolbarMenus();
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

    QQC2.Popup {
        id: textStylePopup;
        x: Kirigami.Units.smallSpacing;
        y: Kirigami.Units.smallSpacing;
        padding: 0;
        contentItem: TextStylePanel {
            document: base.documentPage ? base.documentPage.document.document : null;
            textEditor: base.documentPage ? base.documentPage.textEditor : null;
            onStyleActivated: textStylePopup.close()
        }
    }
    QQC2.Popup {
        id: imageToolsPopup;
        x: base.width - width - Kirigami.Units.smallSpacing;
        y: Kirigami.Units.smallSpacing;
        padding: Kirigami.Units.largeSpacing;
        contentItem: ImageToolsPanel {
            shapeFormat: shapeFormat;
        }
    }

    QQC2.Dialog {
        id: saveBeforeExitDialog
        parent: QQC2.Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: KI18n.i18nc("@title:window", "Save Changes")
        standardButtons: QQC2.Dialog.Save | QQC2.Dialog.Discard | QQC2.Dialog.Cancel

        contentItem: QQC2.Label {
            text: KI18n.i18nc("@info", "The document was modified. Do you want to save it before closing?")
            wrapMode: Text.WordWrap
        }

        onAccepted: base.application.saveDocument(() => base.application.pageStack.layers.pop())
        onDiscarded: {
            ApplicationController.discardChanges()
            base.application.pageStack.layers.pop()
        }
    }
}
