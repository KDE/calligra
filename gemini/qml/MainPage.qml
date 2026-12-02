/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import "panels"
import org.kde.calligra.gemini
import org.kde.calligra 1.0 as Calligra
import org.kde.kirigami 2.7 as Kirigami

Kirigami.Page {
    id: base;
    property string pageName: "MainPage";

    readonly property bool textToolActive: toolManager.currentTool !== null && toolManager.currentTool.toolId() === "TextToolFactory_ID";
    readonly property bool imageToolActive: toolManager.currentTool !== null && toolManager.currentTool.toolId() === "InteractionTool";
    readonly property bool hasNotes: notesPanel.canvas !== null;

    title: ApplicationController.windowTitle;
    topPadding: 0;
    leftPadding: 0;
    rightPadding: 0;
    bottomPadding: 0;

    onBackRequested: event => {
        closeToolbarMenus();
        if (viewLoader.item && viewLoader.item.canvas.document.document.isModified()) {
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
                viewLoader.item.canvas.document.save();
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
                text: i18nc("@info:status font family and point size", "%1 %2", textStylePanel.cursorFont.family, textStylePanel.cursorFont.pointSize);
            }
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Bold");
            icon.name: "format-text-bold";
            visible: base.textToolActive;
            checkable: true;
            checked: textStylePanel.cursorFont ? textStylePanel.cursorFont.bold : false;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Italic");
            icon.name: "format-text-italic";
            visible: base.textToolActive;
            checkable: true;
            checked: textStylePanel.cursorFont ? textStylePanel.cursorFont.italic : false;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Underline");
            icon.name: "format-text-underline";
            visible: base.textToolActive;
            checkable: true;
            checked: textStylePanel.cursorFont ? textStylePanel.cursorFont.underline : false;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "List");
            icon.name: "format-list-unordered";
            visible: base.textToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Align Left");
            icon.name: "format-justify-left";
            visible: base.textToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },

        // Image tool
        Kirigami.Action {
            separator: true;
            visible: base.imageToolActive;
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Insert Image");
            icon.name: "insert-image";
            visible: base.imageToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Freehand");
            icon.name: "draw-freehand";
            visible: base.imageToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Fill Color");
            icon.name: "format-fill-color";
            visible: base.imageToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Line");
            icon.name: "draw-line";
            visible: base.imageToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Shadow");
            icon.name: "edit-shadows";
            visible: base.imageToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: closeToolbarMenus();
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Image Adjustments");
            icon.name: "image-adjust";
            visible: base.imageToolActive;
            displayHint: Kirigami.DisplayHint.IconOnly;
            onTriggered: {
                closeToolbarMenus(true);
                imageToolsPopup.open();
            }
        },

        Kirigami.Action {
            separator: true;
        },
        Kirigami.Action {
            text: i18nc("@action:intoolbar", "Present");
            icon.name: "view-presentation";
            visible: Settings.currentFileClass === Constants.StageMimeType;
            onTriggered: {
                closeToolbarMenus();
                applicationWindow().pageStack.layers.push(presentationDJMode);
                // With an external screen the slides are shown there (see PresentationDJMode),
                // and this window becomes the full screen presenter console.
                if(Qt.application.screens.length > 1) {
                    applicationWindow().showFullScreen();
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

        // Not implemented yet
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Help");
            icon.name: "help-contents";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        },
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Find");
            icon.name: "edit-find";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        },
        Kirigami.Action {
            text: i18nc("@action:inmenu", "Check Spelling");
            icon.name: "tools-check-spelling";
            enabled: false;
            displayHint: Kirigami.DisplayHint.AlwaysHide;
        }
    ]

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
        function onCanvasInteractionStarted() {
            base.closeToolbarMenus(true);
        }
    }
    Component { id: stageView; StageDocumentPage {} }
    Component { id: wordsView; WordsDocumentPage {} }
    Component { id: presentationDJMode; PresentationDJMode { } }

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
            document: viewLoader.item ? viewLoader.item.document : null;
            textEditor: viewLoader.item ? viewLoader.item.textEditor : null;
            zoomLevel: viewLoader.item && viewLoader.item.canvas && viewLoader.item.canvas.zoomAction ? viewLoader.item.canvas.zoomAction.effectiveZoom : 1;
        }
    }
    QQC2.Popup {
        id: imageToolsPopup;
        x: base.width - width - Kirigami.Units.smallSpacing;
        y: Kirigami.Units.smallSpacing;
        padding: 0;
        contentItem: ImageToolsPanel {
            canvas: viewLoader.item && viewLoader.item.canvas ? viewLoader.item.canvas : null;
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

        onAccepted: {
            viewLoader.item.canvas.document.save()
            applicationWindow().pageStack.layers.pop()
        }
        onDiscarded: {
            viewLoader.item.canvas.document.setModified(false)
            applicationWindow().pageStack.layers.pop()
        }
    }
}
