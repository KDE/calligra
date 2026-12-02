/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick 2.0
import QtQuick.Controls as QQC2
import org.kde.kirigami 2.7 as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import "components"
import org.kde.calligra.gemini
import org.kde.calligra 1.0 as Calligra

Item {
    id: base;
    signal canvasInteractionStarted();
    signal loadingFailed(string message);
    property alias document: stageDocument;
    property alias textEditor: stageDocument.textEditor;
    property QtObject canvas: stageCanvas;
    property alias source: stageDocument.source;
    property alias navigateMode: controllerFlickable.enabled;
    property double toolbarOpacity: 1;

    readonly property real zoom: controllerItem.zoom
    readonly property real minimumZoom: controllerItem.minimumZoom
    readonly property real maximumZoom: controllerItem.maximumZoom
    // Whether the zoom follows the size of the slide area
    property bool zoomFits: true

    function setZoom(value) {
        zoomFits = false;
        controllerItem.zoom = value;
    }
    function zoomToFit() {
        zoomFits = true;
        controllerItem.zoomToFit(slideArea.width, slideArea.height);
    }
    Calligra.Document {
        id: stageDocument;
        onStatusChanged: {
            if(status == Calligra.DocumentStatus.Loading) {
                baseLoadingDialog.open();
            }
            else if(status == Calligra.DocumentStatus.Loaded) {
                console.debug("doc and part: " + stageDocument.document + " " + stageDocument.part);
                ApplicationController.setDocAndPart(stageDocument.document, stageDocument.part);
                baseLoadingDialog.hideMe();
                if(base.zoomFits) {
                    Qt.callLater(base.zoomToFit);
                }
            }
            else if(status == Calligra.DocumentStatus.Failed) {
                baseLoadingDialog.close();
                base.loadingFailed(errorMessage);
            }
        }
    }
    onNavigateModeChanged: {
        if(navigateMode === true) {
            // This means we've just changed back from having edited stuff.
            // Consequently we want to deselect all selections. Tell the canvas about that.
            stageDocument.deselectEverything();
            toolManager.requestToolChange("InteractionTool");
        }
    }
    Item {
        id: slideArea;
        onWidthChanged: if(base.zoomFits) Qt.callLater(base.zoomToFit);
        onHeightChanged: if(base.zoomFits) Qt.callLater(base.zoomToFit);
        anchors {
            top: parent.top;
            left: stageNavigator.right;
            right: parent.right;
            bottom: parent.bottom;
            topMargin: Kirigami.Units.gridUnit * 3;
        }
        clip: true;
        Rectangle {
            anchors.fill: parent;
            color: Kirigami.Theme.backgroundColor;
        }

        Item {
            anchors.centerIn: parent;

            width: Math.min(stageDocument.documentSize.width, parent.width);
            height: Math.min(stageDocument.documentSize.height, parent.height);

            Calligra.View {
                id: stageCanvas;
                anchors.fill: parent;
                document: stageDocument;
            }

            Flickable {
                id: controllerFlickable;
                anchors {
                    top: parent.top;
                    left: parent.left;
                    right: parent.right;
                    bottom: enabled ? parent.bottom : parent.top;
                }

                boundsBehavior: stageDocument.documentSize.width < base.width ? Flickable.StopAtBounds : Flickable.DragAndOvershootBounds;

                Calligra.ViewController {
                    id: controllerItem;
                    objectName: "controllerItem";
                    view: stageCanvas;
                    flickable: controllerFlickable;
                    minimumZoom: 0.1;
                    maximumZoom: 4.0;
                    Calligra.LinkArea {
                        anchors.fill: parent;
                        document: stageDocument;
                        onClicked: console.debug("clicked somewhere without a link");
                        onLinkClicked: console.debug("clicked on the link: " + linkTarget);
                        controllerZoom: controllerItem.zoom;
                    }
                }

                PinchArea {
                    x: controllerFlickable.contentX;
                    y: controllerFlickable.contentY;
                    height: controllerFlickable.height;
                    width: controllerFlickable.width;

                    onPinchStarted: {
                        base.canvasInteractionStarted();
                    }
                    onPinchUpdated: {
                        var newCenter = mapToItem( controllerFlickable, pinch.center.x, pinch.center.y );
                        controllerItem.zoomAroundPoint(pinch.scale - pinch.previousScale, newCenter.x, newCenter.y );
                    }
                    onPinchFinished: {
                        controllerFlickable.returnToBounds();
                    }

                    MouseArea {
                        anchors.fill: parent;
                        onClicked: {
                            if(mouse.x < width / 6) {
                                if(stageDocument.currentIndex === 0) {
                                    stageDocument.currentIndex = stageDocument.indexCount - 1;
                                }
                                else {
                                    stageDocument.currentIndex = stageDocument.currentIndex - 1;
                                }
                            }
                            else if(mouse.x > width * 5 / 6) {
                                var currentIndex = stageDocument.currentIndex;
                                stageDocument.currentIndex = stageDocument.currentIndex + 1;
                                if(currentIndex === stageDocument.currentIndex) {
                                    stageDocument.currentIndex = 0;
                                }
                            }
                            base.canvasInteractionStarted();
                        }
                        onDoubleClicked: {
                            if(mouse.x < width / 6 || mouse.x > width * 5 / 6) {
                                // don't accept double-clicks in the navigation zone
                                return;
                            }
                            toolManager.requestToolChange("InteractionTool");
                            base.navigateMode = false;
                            base.canvasInteractionStarted();
                        }
                    }
                }
            }
        }
    }
    Item {
        id: stageNavigator;
        anchors {
            top: parent.top;
            left: parent.left;
            bottom: parent.bottom;
        }
        width: Kirigami.Units.gridUnit * 7.5;
        Rectangle {
            anchors.fill: parent;
            color: Kirigami.Theme.backgroundColor
        }
        Rectangle {
            anchors {
                top: parent.top;
                right: parent.right;
                bottom: parent.bottom;
            }
            width: 1;
            color: "black";
            opacity: 0.1;
        }
        ListView {
            id: navigatorListView;
            anchors {
                fill: parent;
                topMargin: Kirigami.Units.gridUnit * 3;
            }
            model: Calligra.ContentsModel {
                    id: stageNavigatorModel;
                    document: stageDocument;
                    thumbnailSize: Qt.size(Kirigami.Units.gridUnit * 3.25 * 2, (navigatorListView.width - Kirigami.Units.gridUnit * 1.75) * 2);
                }
            delegate: Delegates.RoundedItemDelegate {
                height: Kirigami.Units.gridUnit * 4.25;
                width: ListView.view.width;

                highlighted: stageDocument.currentIndex === index
                Accessible.name: String(index + 1)
                onClicked: {
                    stageDocument.currentIndex = index
                    base.canvasInteractionStarted()
                }
                contentItem: Item {
                    QQC2.Label {
                        anchors {
                            top: parent.top;
                            left: parent.left;
                            bottom: parent.bottom;
                        }
                        width: Kirigami.Units.gridUnit * 1.25;
                        text: index + 1;
                        horizontalAlignment: Text.AlignHCenter;
                        verticalAlignment: Text.AlignVCenter;
                    }
                    Calligra.ImageDataItem {
                        anchors {
                            top: parent.top;
                            right: parent.right;
                            bottom: parent.bottom;
                            margins: Kirigami.Units.largeSpacing;
                        }
                        width: parent.width - Kirigami.Units.gridUnit * 1.75;
                        data: model.thumbnail;
                    }
                }
            }
        }
    }
    ZoomWheelHandler {
        anchors.fill: slideArea
        flickable: controllerFlickable
        viewController: controllerItem
        onZoomed: base.zoomFits = false
    }
}
