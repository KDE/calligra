/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs as Dialogs
import QtCore
import "components"
import "panels"
import org.kde.calligra.gemini
import org.kde.calligra 1.0 as Calligra
import org.kde.kirigami 2.7 as Kirigami

Kirigami.Page {
    id: base;
    property string pageName: "MainPage";
    required property WelcomePage application;

    readonly property bool textToolActive: toolManager.currentTool !== null && toolManager.currentTool.toolId() === "TextToolFactory_ID";
    readonly property bool imageToolActive: toolManager.currentTool !== null && toolManager.currentTool.toolId() === "InteractionTool";
    readonly property bool hasNotes: notesPanel.canvas !== null;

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
        closeToolbarMenus();
        if (ApplicationController.isDocumentModified()) {
            event.accepted = true;
            saveBeforeExitDialog.open();
        }
    }

    function openFileReal(fileName) {
        if(Settings.currentFileClass === Constants.WordsMimeType) {
            viewLoader.sourceComponent = wordsView;
        } else if(Settings.currentFileClass === Constants.StageMimeType) {
            viewLoader.sourceComponent = stageView;
        } else {
            if(Settings.currentFile !== "") {
                console.debug("BANG!");
            }
        }
        if(viewLoader.item) {
            if(fileName.indexOf("://") > 0) {
                viewLoader.item.source = fileName;
            } else {
                if(fileName[0] !== "/") {
                    fileName = "/" + fileName;
                }
                viewLoader.item.source = "file://" + fileName;
            }
        }
    }

    // Apply a format change and give the keyboard focus back to the document
    function applyFormat(change) {
        closeToolbarMenus();
        change();
        if (viewLoader.item) {
            viewLoader.item.canvas.forceActiveFocus();
        }
    }

    // Ask for a color, then pass it to onAccepted
    function pickColor(title, color, onAccepted) {
        closeToolbarMenus();
        colorDialog.title = title;
        colorDialog.selectedColor = color.valid ? color : "black";
        colorDialog.acceptCallback = onAccepted;
        colorDialog.open();
    }

    function openFind(): void {
        closeToolbarMenus();
        findBar.visible = true;
        findBar.focusSearchField();
    }

    function closeFind(): void {
        findBar.visible = false;
        if (viewLoader.item) {
            viewLoader.item.canvas.forceActiveFocus();
        }
    }

    function zoomBy(factor) {
        if (viewLoader.item) {
            viewLoader.item.setZoom(viewLoader.item.zoom * factor);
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
        enabled: viewLoader.item !== null
        onActivated: viewLoader.item.setZoom(1)
    }

    // Close the tool popups, optionally leaving the notes panel open
    function closeToolbarMenus(keepNotes) {
        textStylePopup.close();
        imageToolsPopup.close();
        if (!keepNotes) {
            notesPopup.close();
        }
    }

    actions: [
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Save");
            icon.name: "document-save";
            onTriggered: {
                closeToolbarMenus();
                base.application.saveDocument(null);
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Undo");
            icon.name: "edit-undo";
            enabled: ApplicationController.canUndo;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus();
                ApplicationController.undo();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Redo");
            icon.name: "edit-redo";
            enabled: ApplicationController.canRedo;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus();
                ApplicationController.redo();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar Stop editing the document", "Done");
            icon.name: "dialog-ok";
            visible: viewLoader.item ? !viewLoader.item.navigateMode : false;
            onTriggered: {
                closeToolbarMenus();
                viewLoader.item.navigateMode = true;
            }
        },

        // Text tool
        Kirigami.Action {
            separator: true;
            visible: base.textToolActive;
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Text Style");
            icon.name: "format-text-rich";
            visible: base.textToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus(true);
                textStylePopup.open();
            }
        },
        Kirigami.Action {
            visible: base.textToolActive;
            displayComponent: QQC2.Label {
                text: i18nc("@info:status font family and point size", "%1 %2", textFormat.fontFamily, textFormat.fontSize);
            }
        },
        FormatAction {
            text: i18nc("@action:intoolbar", "Bold");
            icon.name: "format-text-bold";
            visible: base.textToolActive;
            formatActive: textFormat.bold;
            onFormatToggled: active => base.applyFormat(() => textFormat.bold = active);
        },
        FormatAction {
            text: i18nc("@action:intoolbar", "Italic");
            icon.name: "format-text-italic";
            visible: base.textToolActive;
            formatActive: textFormat.italic;
            onFormatToggled: active => base.applyFormat(() => textFormat.italic = active);
        },
        FormatAction {
            text: i18nc("@action:intoolbar", "Underline");
            icon.name: "format-text-underline";
            visible: base.textToolActive;
            formatActive: textFormat.underline;
            onFormatToggled: active => base.applyFormat(() => textFormat.underline = active);
        },
        FormatAction {
            text: i18nc("@action:intoolbar", "Bullet List");
            icon.name: "format-list-unordered";
            visible: base.textToolActive;
            formatActive: textFormat.bulletList;
            onFormatToggled: active => base.applyFormat(() => textFormat.bulletList = active);
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Alignment");
            icon.name: ["format-justify-left", "format-justify-center", "format-justify-right", "format-justify-fill"][textFormat.alignment];
            visible: base.textToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;

            FormatAction {
                text: i18nc("@action:inmenu", "Align Left");
                icon.name: "format-justify-left";
                formatActive: textFormat.alignment === TextFormat.AlignLeft;
                onFormatToggled: base.applyFormat(() => textFormat.alignment = TextFormat.AlignLeft);
            }
            FormatAction {
                text: i18nc("@action:inmenu", "Align Center");
                icon.name: "format-justify-center";
                formatActive: textFormat.alignment === TextFormat.AlignCenter;
                onFormatToggled: base.applyFormat(() => textFormat.alignment = TextFormat.AlignCenter);
            }
            FormatAction {
                text: i18nc("@action:inmenu", "Align Right");
                icon.name: "format-justify-right";
                formatActive: textFormat.alignment === TextFormat.AlignRight;
                onFormatToggled: base.applyFormat(() => textFormat.alignment = TextFormat.AlignRight);
            }
            FormatAction {
                text: i18nc("@action:inmenu", "Justify");
                icon.name: "format-justify-fill";
                formatActive: textFormat.alignment === TextFormat.AlignJustify;
                onFormatToggled: base.applyFormat(() => textFormat.alignment = TextFormat.AlignJustify);
            }
        },

        // Image tool
        Kirigami.Action {
            separator: true;
            visible: base.imageToolActive;
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Insert Image…");
            icon.name: "insert-image";
            visible: base.imageToolActive && shapeFormat.canInsertImage;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus();
                insertImageDialog.open();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Fill");
            icon.name: "format-fill-color";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;

            Kirigami.Action {
                text: i18nc("@action:inmenu", "Fill Color…");
                icon.name: "color-picker";
                onTriggered: base.pickColor(i18nc("@title:window", "Fill Color"), shapeFormat.fillColor, color => shapeFormat.fillColor = color);
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "No Fill");
                enabled: shapeFormat.fillColor.valid;
                onTriggered: shapeFormat.removeFill();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Outline");
            icon.name: "draw-line";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;

            Kirigami.Action {
                text: i18nc("@action:inmenu", "Outline Color…");
                icon.name: "color-picker";
                onTriggered: base.pickColor(i18nc("@title:window", "Outline Color"), shapeFormat.strokeColor, color => shapeFormat.strokeColor = color);
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "No Outline");
                enabled: shapeFormat.strokeColor.valid;
                onTriggered: shapeFormat.removeStroke();
            }
        },
        FormatAction {
            text: i18nc("@action:intoolbar", "Shadow");
            icon.name: "edit-shadows";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            formatActive: shapeFormat.shadow;
            onFormatToggled: active => shapeFormat.shadow = active;
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Arrange");
            icon.name: "object-order-front";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;

            Kirigami.Action {
                text: i18nc("@action:inmenu", "Bring to Front");
                icon.name: "object-order-front";
                onTriggered: shapeFormat.bringToFront();
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Raise");
                icon.name: "object-order-raise";
                onTriggered: shapeFormat.raise();
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Lower");
                icon.name: "object-order-lower";
                onTriggered: shapeFormat.lower();
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Send to Back");
                icon.name: "object-order-back";
                onTriggered: shapeFormat.sendToBack();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Opacity");
            icon.name: "image-adjust";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus(true);
                imageToolsPopup.open();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Delete");
            icon.name: "edit-delete";
            visible: base.imageToolActive;
            enabled: shapeFormat.hasSelection;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus();
                shapeFormat.deleteSelection();
            }
        },

        Kirigami.Action {
            separator: true;
        },
        Kirigami.Action {
            text: viewLoader.item ? i18nc("@action:intoolbar %1 is the zoom level", "%1%", Math.round(viewLoader.item.zoom * 100)) : "";
            tooltip: i18nc("@info:tooltip", "Zoom");
            icon.name: "zoom";
            visible: viewLoader.item !== null;

            Kirigami.Action {
                text: i18nc("@action:inmenu", "Zoom In");
                icon.name: "zoom-in";
                enabled: viewLoader.item && viewLoader.item.zoom < viewLoader.item.maximumZoom;
                onTriggered: base.zoomBy(1.25);
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Zoom Out");
                icon.name: "zoom-out";
                enabled: viewLoader.item && viewLoader.item.zoom > viewLoader.item.minimumZoom;
                onTriggered: base.zoomBy(0.8);
            }
            Kirigami.Action {
                separator: true;
            }
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Actual Size");
                icon.name: "zoom-original";
                onTriggered: viewLoader.item.setZoom(1);
            }
            Kirigami.Action {
                text: Settings.currentFileClass === Constants.StageMimeType
                    ? i18nc("@action:inmenu", "Fit Slide")
                    : i18nc("@action:inmenu", "Fit Width");
                icon.name: Settings.currentFileClass === Constants.StageMimeType ? "zoom-fit-best" : "zoom-fit-width";
                checkable: true;
                checked: viewLoader.item ? viewLoader.item.zoomFits : false;
                onTriggered: {
                    viewLoader.item.zoomToFit();
                    checked = Qt.binding(() => viewLoader.item ? viewLoader.item.zoomFits : false);
                }
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Present");
            icon.name: "view-presentation";
            visible: Settings.currentFileClass === Constants.StageMimeType;
            onTriggered: {
                closeToolbarMenus();
                base.application.pageStack.layers.push(presentationDJMode);
                // With an external screen the slides are shown there (see PresentationDJMode),
                // and this window becomes the full screen presenter console.
                if(Qt.application.screens.length > 1) {
                    base.application.showFullScreen();
                }
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Notes");
            icon.name: "comment-new";
            visible: base.hasNotes;
            onTriggered: {
                closeToolbarMenus();
                notesPopup.open();
            }
        },

        Kirigami.Action {
            text: i18nc("@action:inmenu", "Save As…");
            icon.name: "document-save-as";
            shortcut: StandardKey.SaveAs;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: {
                closeToolbarMenus();
                base.application.saveDocumentAs();
            }
        },
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Export as PDF…");
            icon.name: "application-pdf";
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: {
                closeToolbarMenus();
                base.application.exportToPdf();
            }
        },
        Kirigami.Action {
            separator: true;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        },

        // Not implemented yet
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Help");
            icon.name: "help-contents";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        },
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Find…");
            icon.name: "edit-find";
            enabled: viewLoader.item !== null;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
            onTriggered: base.openFind();
        },
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Check Spelling");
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
        document: viewLoader.item ? viewLoader.item.document.document : null;
        onSlideRequested: index => {
            if (viewLoader.item && viewLoader.item.goToSlide) {
                viewLoader.item.goToSlide(index);
            }
        }
    }
    Shortcut {
        sequence: StandardKey.Find;
        enabled: viewLoader.item !== null;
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
        title: i18nc("@title:window", "Insert Image");
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation);
        nameFilters: [i18nc("@item:inlistbox file dialog filter", "Images (*.png *.jpg *.jpeg *.gif *.bmp *.svg *.webp)")];
        onAccepted: shapeFormat.insertImage(selectedFile);
    }
    TextFormat {
        id: textFormat;
        textEditor: viewLoader.item ? viewLoader.item.textEditor : null;
    }
    ToolManager {
        id: toolManager;
        onCurrentToolChanged: console.debug("Current tool is now " + currentTool.toolId());
    }
    Loader {
        id: viewLoader;
        anchors.fill: parent;
    }
    Connections {
        target: viewLoader.item;
        // ok, so this looks weird, but we explicitly want to keep the notes
        // panel open unless they're interacting with the other gui bits, not
        // if they're moving through the document
        function onLoadingFailed(message: string): void {
            const fileName = Settings.currentFile;
            // Leave the document page once its loading code has returned
            Qt.callLater(() => {
                base.application.showOpenError(fileName, message);
                base.application.pageStack.layers.pop();
            });
        }
        function onCanvasInteractionStarted() {
            base.closeToolbarMenus(true);
        }
    }
    Component { id: stageView; StageDocumentPage {} }
    Component { id: wordsView; WordsDocumentPage {} }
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
        document: viewLoader.item ? viewLoader.item.document : null;
        thumbnailSize: Qt.size(base.width, base.height);
    }

    QQC2.Popup {
        id: textStylePopup;
        x: Kirigami.Units.smallSpacing;
        y: Kirigami.Units.smallSpacing;
        padding: 0;
        contentItem: TextStylePanel {
            id: textStylePanel;
            document: viewLoader.item ? viewLoader.item.document.document : null;
            textEditor: viewLoader.item ? viewLoader.item.textEditor : null;
            zoomLevel: viewLoader.item ? viewLoader.item.zoom : 1;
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
    QQC2.Popup {
        id: notesPopup;
        x: base.width - width - Kirigami.Units.smallSpacing;
        y: Kirigami.Units.smallSpacing;
        padding: 0;
        closePolicy: QQC2.Popup.CloseOnEscape;
        contentItem: NotesPanel {
            id: notesPanel;
            canvas: viewLoader.item && viewLoader.item.canvas && viewLoader.item.canvas.notes ? viewLoader.item.canvas : null;
        }
    }

    QQC2.Dialog {
        id: saveBeforeExitDialog
        parent: QQC2.Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: i18nc("@title:window", "Save Changes")
        standardButtons: QQC2.Dialog.Save | QQC2.Dialog.Discard | QQC2.Dialog.Cancel

        contentItem: QQC2.Label {
            text: i18nc("@info", "The document was modified. Do you want to save it before closing?")
            wrapMode: Text.WordWrap
        }

        onAccepted: base.application.saveDocument(() => base.application.pageStack.layers.pop())
        onDiscarded: {
            ApplicationController.discardChanges()
            base.application.pageStack.layers.pop()
        }
    }
}
