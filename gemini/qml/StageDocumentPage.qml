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
import org.kde.calligra.gemini
import org.kde.calligra as Calligra
import org.kde.ki18n

Item {
    id: base

    signal canvasInteractionStarted()
    signal loadingFailed(string message)

    property alias document: stageDocument
    property alias textEditor: stageDocument.textEditor
    property QtObject canvas: stageCanvas
    property alias source: stageDocument.source
    property alias navigateMode: controllerFlickable.enabled

    readonly property real zoom: controllerItem.zoom
    readonly property real minimumZoom: controllerItem.minimumZoom
    readonly property real maximumZoom: controllerItem.maximumZoom
    // Whether the zoom follows the size of the slide area
    property bool zoomFits: true

    function setZoom(value: real): void {
        zoomFits = false;
        controllerItem.zoom = value;
    }

    function zoomToFit(): void {
        zoomFits = true;
        controllerItem.zoomToFit(slideArea.width, slideArea.height);
    }

    function goToSlide(index: int): void {
        if (index >= 0 && index < stageDocument.indexCount) {
            stageDocument.currentIndex = index;
        }
    }

    onNavigateModeChanged: {
        if (navigateMode) {
            // Back from editing, so drop the selection
            stageDocument.deselectEverything();
            toolManager.requestToolChange("InteractionTool");
        }
    }

    Calligra.Document {
        id: stageDocument

        onStatusChanged: {
            if (status == Calligra.DocumentStatus.Loading) {
                baseLoadingDialog.open();
            } else if (status == Calligra.DocumentStatus.Loaded) {
                ApplicationController.setDocAndPart(stageDocument.document, stageDocument.part);
                baseLoadingDialog.hideMe();
                if (base.zoomFits) {
                    Qt.callLater(base.zoomToFit);
                }
            } else if (status == Calligra.DocumentStatus.Failed) {
                baseLoadingDialog.close();
                base.loadingFailed(errorMessage);
            }
        }
        onCurrentIndexChanged: slideList.positionViewAtIndex(currentIndex, ListView.Contain)
    }

    // Only while browsing, the keys belong to the canvas while editing
    Shortcut {
        sequences: [StandardKey.MoveToPreviousPage]
        enabled: base.navigateMode && base.visible
        onActivated: base.goToSlide(stageDocument.currentIndex - 1)
    }
    Shortcut {
        sequences: [StandardKey.MoveToNextPage]
        enabled: base.navigateMode && base.visible
        onActivated: base.goToSlide(stageDocument.currentIndex + 1)
    }

    QQC2.ScrollView {
        id: slideSidebar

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
            id: slideList

            topMargin: Kirigami.Units.smallSpacing
            bottomMargin: Kirigami.Units.smallSpacing
            model: Calligra.ContentsModel {
                document: stageDocument
                thumbnailSize: Qt.size(Kirigami.Units.gridUnit * 12, Kirigami.Units.gridUnit * 9)
            }

            delegate: Delegates.RoundedItemDelegate {
                id: slideDelegate

                required property int index
                required property var thumbnail

                width: ListView.view.width
                highlighted: stageDocument.currentIndex === index
                text: KI18n.i18nc("@info:tooltip", "Slide %1", index + 1)
                onClicked: {
                    base.goToSlide(index);
                    base.canvasInteractionStarted();
                }

                contentItem: Column {
                    spacing: Kirigami.Units.smallSpacing

                    Thumbnail {
                        width: parent.width
                        height: Kirigami.Units.gridUnit * 4
                        image: slideDelegate.thumbnail
                    }
                    QQC2.Label {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: slideDelegate.index + 1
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
            left: slideSidebar.right
            bottom: parent.bottom
        }
    }

    Item {
        id: slideArea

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
        onHeightChanged: {
            if (base.zoomFits) {
                Qt.callLater(base.zoomToFit);
            }
        }

        Rectangle {
            anchors.fill: parent
            color: Kirigami.Theme.backgroundColor
        }

        Item {
            anchors.centerIn: parent
            width: Math.min(stageDocument.documentSize.width, parent.width)
            height: Math.min(stageDocument.documentSize.height, parent.height)

            Calligra.View {
                id: stageCanvas
                anchors.fill: parent
                document: stageDocument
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

                Calligra.ViewController {
                    id: controllerItem
                    objectName: "controllerItem"
                    view: stageCanvas
                    flickable: controllerFlickable
                    minimumZoom: 0.1
                    maximumZoom: 4.0

                    Calligra.LinkArea {
                        anchors.fill: parent
                        document: stageDocument
                        controllerZoom: controllerItem.zoom
                    }
                }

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
                            toolManager.requestToolChange("InteractionTool");
                            base.navigateMode = false;
                            base.canvasInteractionStarted();
                        }
                    }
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
