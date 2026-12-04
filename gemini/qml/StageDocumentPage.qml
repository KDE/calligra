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
import org.kde.calligra.gemini
import org.kde.calligra as Calligra
import org.kde.ki18n

DocumentPage {
    id: base

    document: stageDocument
    canvas: stageCanvas
    viewController: controllerItem
    zoomFits: true

    onFitRequested: controllerItem.zoomToFit(slideArea.width, slideArea.height)

    function goToSlide(index: int): void {
        if (index >= 0 && index < stageDocument.indexCount) {
            stageDocument.currentIndex = index;
        }
    }

    onNavigateModeChanged: {
        if (navigateMode) {
            // Back from editing, so drop the selection
            stageDocument.deselectEverything();
            ToolManager.requestToolChange("InteractionTool");
        }
    }

    Calligra.Document {
        id: stageDocument

        onStatusChanged: {
            if (status == Calligra.DocumentStatus.Loaded) {
                ApplicationController.setCurrentDocument(stageDocument.document);
                if (base.zoomFits) {
                    Qt.callLater(base.zoomToFit);
                }
            } else if (status == Calligra.DocumentStatus.Failed) {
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

    thumbnailDrawer: QQC2.Drawer {
        id: drawer

        parent: QQC2.Overlay.overlay
        width: Math.min(base.width * 0.8, Kirigami.Units.gridUnit * 12)
        height: parent ? parent.height : base.height
        interactive: base.compactLayout
        contentItem: Item {}
    }

    QQC2.ScrollView {
        id: slideSidebar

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
                    drawer.close();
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
        visible: !base.compactLayout
        x: slideSidebar.width
        anchors {
            top: parent.top
            bottom: parent.bottom
        }
    }

    Item {
        id: slideArea

        anchors {
            top: parent.top
            left: base.compactLayout ? parent.left : sidebarSeparator.right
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

                enabled: base.navigateMode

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
                        controllerItem.zoomAroundPoint(controllerItem.zoom * (pinch.scale / pinch.previousScale - 1), center.x, center.y);
                        base.zoomFits = false;
                    }
                    onPinchFinished: controllerFlickable.returnToBounds()

                    MouseArea {
                        anchors.fill: parent
                        onClicked: base.canvasInteractionStarted()
                        onDoubleClicked: {
                            ToolManager.requestToolChange("InteractionTool");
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
