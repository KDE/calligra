/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import "components"
import org.kde.calligra as Calligra
import org.kde.calligra.gemini
import org.kde.ki18n

DocumentPage {
    id: base

    document: wordsDocument
    canvas: wordsCanvas
    viewController: controllerItem
    zoomFits: compactLayout

    // The page at the top of the view, starting at 1
    readonly property int currentPage: {
        controllerFlickable.contentY; // Re-evaluate when scrolling
        return wordsDocument.currentIndex;
    }

    onFitRequested: controllerItem.zoomToFitWidth(documentArea.width - Kirigami.Units.gridUnit * 2)

    // Scroll to the top of a page, page numbers start at 1
    function goToPage(page: int): void {
        // Setting Document.currentIndex is zero based
        wordsDocument.currentIndex = page - 1;
    }

    function startEditing(): void {
        if (!ToolManager.startEditingPage(wordsDocument.document, currentPage)) {
            return;
        }
        enterEditMode();
    }

    function enterEditMode(): void {
        navigateMode = false;
        wordsCanvas.forceActiveFocus();
        Qt.inputMethod.show();
        canvasInteractionStarted();
    }

    onNavigateModeChanged: {
        if (navigateMode) {
            // Back from editing, so drop the selection
            wordsDocument.deselectEverything();
            ToolManager.requestToolChange("PageToolFactory_ID");
        }
    }

    Calligra.Document {
        id: wordsDocument

        onStatusChanged: {
            if (status == Calligra.DocumentStatus.Loaded) {
                ApplicationController.setCurrentDocument(wordsDocument.document);
                if (base.zoomFits) {
                    Qt.callLater(base.zoomToFit);
                }
            } else if (status == Calligra.DocumentStatus.Failed) {
                base.loadingFailed(errorMessage);
            }
        }
    }

    Calligra.ContentsModel {
        id: wordsContentModel
        document: wordsDocument
        useToC: false
        thumbnailSize: Qt.size(Kirigami.Units.gridUnit * 6, Kirigami.Units.gridUnit * 8)
    }

    onCurrentPageChanged: pageList.positionViewAtIndex(currentPage - 1, ListView.Contain)

    thumbnailDrawer: QQC2.Drawer {
        id: drawer

        parent: QQC2.Overlay.overlay
        width: Math.min(base.width * 0.8, Kirigami.Units.gridUnit * 12)
        height: parent ? parent.height : base.height
        interactive: base.compactLayout
        contentItem: Item {}
    }

    QQC2.ScrollView {
        id: pageSidebar

        parent: base.compactLayout ? drawer.contentItem : base

        anchors {
            top: parent.top
            left: parent.left
            bottom: parent.bottom
        }
        width: base.compactLayout ? parent.width : Kirigami.Units.gridUnit * 8

        QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

        background: Rectangle {
            color: Kirigami.Theme.backgroundColor
            Kirigami.Theme.colorSet: Kirigami.Theme.View
        }

        ListView {
            id: pageList

            model: wordsContentModel
            topMargin: Kirigami.Units.smallSpacing
            bottomMargin: Kirigami.Units.smallSpacing

            delegate: Delegates.RoundedItemDelegate {
                id: pageDelegate

                required property int index
                required property var thumbnail

                width: ListView.view.width
                highlighted: base.currentPage === index + 1
                text: KI18n.i18nc("@info:tooltip page number", "Page %1", index + 1)
                onClicked: {
                    base.goToPage(index + 1);
                    drawer.close();
                    base.canvasInteractionStarted();
                }

                contentItem: Column {
                    spacing: Kirigami.Units.smallSpacing

                    Thumbnail {
                        width: parent.width
                        height: Kirigami.Units.gridUnit * 8
                        image: pageDelegate.thumbnail
                    }
                    QQC2.Label {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: pageDelegate.index + 1
                        Accessible.ignored: true
                    }
                }
            }
        }
    }

    Kirigami.Separator {
        id: sidebarSeparator
        visible: !base.compactLayout
        x: pageSidebar.width
        anchors {
            top: parent.top
            bottom: parent.bottom
        }
    }

    Item {
        id: documentArea

        anchors {
            top: parent.top
            left: base.compactLayout ? parent.left : sidebarSeparator.right
            right: parent.right
            bottom: parent.bottom
        }
        clip: true

        // The virtual keyboard or the format drawer opened
        onHeightChanged: {
            if (!base.navigateMode) {
                Qt.callLater(wordsCanvas.ensureCursorVisible);
            }
        }
        onWidthChanged: {
            if (base.zoomFits) {
                Qt.callLater(base.zoomToFit);
            }
        }

        Rectangle {
            anchors.fill: parent
            color: Kirigami.Theme.backgroundColor
        }

        // Keeps the scroll bars available while the canvas has input.
        Flickable {
            id: bgScrollArea

            anchors.fill: parent
            contentWidth: wordsDocument.documentSize.width
            contentHeight: wordsDocument.documentSize.height
            boundsBehavior: Flickable.StopAtBounds

            onContentXChanged: controllerFlickable.contentX = contentX
            onContentYChanged: controllerFlickable.contentY = contentY

            QQC2.ScrollBar.vertical: verticalScrollBar
            QQC2.ScrollBar.horizontal: horizontalScrollBar
        }

        Item {
            id: wordsContentItem

            anchors {
                top: parent.top
                bottom: parent.bottom
                horizontalCenter: parent.horizontalCenter
            }
            width: Math.min(wordsDocument.documentSize.width, documentArea.width)

            Calligra.View {
                id: wordsCanvas
                anchors.fill: parent
                document: wordsDocument
                onAboutToPress: position => {
                    if (!base.navigateMode) {
                        ToolManager.selectToolAt(position);
                    }
                }
            }

            Flickable {
                id: controllerFlickable

                enabled: base.navigateMode || base.touchEditing

                anchors.fill: parent
                boundsBehavior: Flickable.StopAtBounds

                onContentXChanged: bgScrollArea.contentX = contentX
                onContentYChanged: bgScrollArea.contentY = contentY

                CanvasTouchArea {
                    flickable: controllerFlickable
                    viewController: controllerItem
                    canvas: wordsCanvas
                    editing: !base.navigateMode
                    selectWords: ToolManager.currentToolId === "TextToolFactory_ID"
                    movesAt: point => ToolManager.isOnSelectedShape(point)
                    onTapped: {
                        if (ToolManager.currentToolId === "TextToolFactory_ID") {
                            Qt.inputMethod.show();
                        } else {
                            Qt.inputMethod.hide();
                        }
                    }
                    onInteractionStarted: base.canvasInteractionStarted()
                    onZoomed: base.zoomFits = false
                    onEditRequested: position => {
                        base.startEditing();
                        if (!base.navigateMode) {
                            wordsCanvas.click(position);
                        }
                    }
                }

                Calligra.ViewController {
                    id: controllerItem
                    objectName: "controllerItem"
                    view: wordsCanvas
                    flickable: controllerFlickable
                    zoom: 1.0
                    minimumZoom: 0.25
                    maximumZoom: 4.0
                }
            }
        }

        QQC2.ScrollBar {
            id: verticalScrollBar
            anchors {
                top: parent.top
                right: parent.right
                bottom: horizontalScrollBar.top
            }
        }
        QQC2.ScrollBar {
            id: horizontalScrollBar
            anchors {
                left: parent.left
                right: verticalScrollBar.left
                bottom: parent.bottom
            }
        }

        function scrollWheel(event): void {
            const pixels = event.pixelDelta;
            const hasPixels = pixels.x !== 0 || pixels.y !== 0;
            const dx = hasPixels ? pixels.x : event.angleDelta.x / 3;
            const dy = hasPixels ? pixels.y : event.angleDelta.y / 3;
            const x = Math.max(0, Math.min(bgScrollArea.contentWidth - bgScrollArea.width, bgScrollArea.contentX - dx));
            const y = Math.max(0, Math.min(bgScrollArea.contentHeight - bgScrollArea.height, bgScrollArea.contentY - dy));
            event.accepted = x !== bgScrollArea.contentX || y !== bgScrollArea.contentY;
            bgScrollArea.contentX = x;
            bgScrollArea.contentY = y;
        }

        component ScrollWheelHandler: WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            acceptedModifiers: Qt.NoModifier
            target: null
        }

        ScrollWheelHandler {
            orientation: Qt.Horizontal
            onWheel: event => documentArea.scrollWheel(event)
        }
        ScrollWheelHandler {
            orientation: Qt.Vertical
            onWheel: event => {
                if (event.pixelDelta.x === 0 && event.angleDelta.x === 0) {
                    documentArea.scrollWheel(event);
                }
            }
        }

        ZoomWheelHandler {
            anchors.fill: parent
            flickable: controllerFlickable
            viewController: controllerItem
            onZoomed: base.zoomFits = false
        }
    }
}
