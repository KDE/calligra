/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import "components"
import org.kde.calligra as Calligra
import org.kde.calligra.gemini

Item {
    id: base

    signal canvasInteractionStarted()
    signal loadingFailed(string message)

    property alias document: wordsDocument
    property alias textEditor: wordsDocument.textEditor
    property QtObject canvas: wordsCanvas
    property alias source: wordsDocument.source
    property alias navigateMode: controllerFlickable.enabled

    readonly property real zoom: controllerItem.zoom
    readonly property real minimumZoom: controllerItem.minimumZoom
    readonly property real maximumZoom: controllerItem.maximumZoom
    // Whether the zoom follows the width of the page
    property bool zoomFits: false

    // The page at the top of the view, starting at 1
    readonly property int currentPage: {
        controllerFlickable.contentY; // Re-evaluate when scrolling
        return wordsDocument.currentIndex;
    }

    function setZoom(value: real): void {
        zoomFits = false;
        controllerItem.zoom = value;
    }

    function zoomToFit(): void {
        zoomFits = true;
        controllerItem.zoomToFitWidth(documentArea.width - Kirigami.Units.gridUnit * 2);
    }

    // Scroll to the top of a page, page numbers start at 1
    function goToPage(page: int): void {
        // Setting Document.currentIndex is zero based
        wordsDocument.currentIndex = page - 1;
    }

    function scrollToEnd(): void {
        controllerFlickable.contentY = controllerFlickable.contentHeight - controllerFlickable.height;
    }

    onNavigateModeChanged: {
        if (navigateMode) {
            // Back from editing, so drop the selection
            wordsDocument.deselectEverything();
            toolManager.requestToolChange("PageToolFactory_ID");
        }
    }

    Calligra.Document {
        id: wordsDocument

        onStatusChanged: {
            if (status == Calligra.DocumentStatus.Loading) {
                baseLoadingDialog.open();
            } else if (status == Calligra.DocumentStatus.Loaded) {
                ApplicationController.setDocAndPart(wordsDocument.document, wordsDocument.part);
                baseLoadingDialog.hideMe();
            } else if (status == Calligra.DocumentStatus.Failed) {
                baseLoadingDialog.close();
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

    QQC2.ScrollView {
        id: pageSidebar

        anchors {
            top: parent.top
            left: parent.left
            bottom: parent.bottom
        }
        width: Kirigami.Units.gridUnit * 8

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
                text: i18nc("@info:tooltip page number", "Page %1", index + 1)
                onClicked: {
                    base.goToPage(index + 1);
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
        anchors {
            top: parent.top
            left: pageSidebar.right
            bottom: parent.bottom
        }
    }

    Item {
        id: documentArea

        anchors {
            top: parent.top
            left: sidebarSeparator.right
            right: parent.right
            bottom: parent.bottom
        }
        clip: true

        onWidthChanged: {
            if (base.zoomFits) {
                Qt.callLater(base.zoomToFit);
            }
        }

        Rectangle {
            anchors.fill: parent
            color: Kirigami.Theme.backgroundColor
        }

        // Scrolls with the wheel and the scroll bar, also while the canvas has the
        // input in edit mode
        Flickable {
            id: bgScrollArea

            anchors.fill: parent
            contentHeight: wordsDocument.documentSize.height
            boundsBehavior: Flickable.StopAtBounds

            QQC2.ScrollBar.vertical: verticalScrollBar
        }
        Binding {
            target: controllerFlickable
            property: "contentY"
            value: bgScrollArea.contentY
            when: controllerFlickable.verticalVelocity === 0
        }
        Binding {
            target: bgScrollArea
            property: "contentY"
            value: controllerFlickable.contentY
            when: bgScrollArea.verticalVelocity === 0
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
            }

            Flickable {
                id: controllerFlickable

                anchors {
                    top: parent.top
                    left: parent.left
                    right: parent.right
                    // Out of the way in edit mode, so the canvas gets the input
                    bottom: enabled ? parent.bottom : parent.top
                }
                boundsBehavior: Flickable.StopAtBounds

                PinchArea {
                    x: controllerFlickable.contentX
                    y: controllerFlickable.contentY
                    width: controllerFlickable.width
                    height: controllerFlickable.height

                    onPinchStarted: base.canvasInteractionStarted()
                    onPinchUpdated: pinch => {
                        const center = mapToItem(controllerFlickable, pinch.center.x, pinch.center.y);
                        controllerItem.zoomAroundPoint(pinch.scale - pinch.previousScale, center.x, center.y);
                        base.zoomFits = false;
                    }
                    onPinchFinished: controllerFlickable.returnToBounds()

                    MouseArea {
                        anchors.fill: parent
                        onClicked: base.canvasInteractionStarted()
                        onDoubleClicked: {
                            toolManager.requestToolChange("TextToolFactory_ID");
                            base.navigateMode = false;
                            base.canvasInteractionStarted();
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
                bottom: parent.bottom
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
