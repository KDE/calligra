// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.calligra as Calligra
import org.kde.calligra.gemini
import org.kde.ki18n

DocumentPage {
    id: base

    document: sheetsDocument
    canvas: sheetsCanvas
    viewController: controllerItem
    // Cells are selected and edited with the pointer, so start in edit mode
    navigateMode: false

    onFitRequested: controllerItem.zoomToFitWidth(documentArea.width)

    onNavigateModeChanged: {
        if (!navigateMode) {
            ToolManager.requestToolChange("KSpreadCellToolId");
        }
    }

    Calligra.Document {
        id: sheetsDocument

        onStatusChanged: {
            if (status == Calligra.DocumentStatus.Loaded) {
                ApplicationController.setCurrentDocument(sheetsDocument.document);
                if (!base.navigateMode) {
                    ToolManager.requestToolChange("KSpreadCellToolId");
                }
            } else if (status == Calligra.DocumentStatus.Failed) {
                base.loadingFailed(errorMessage);
            }
        }
    }

    Calligra.ContentsModel {
        id: sheetsContentModel
        document: sheetsDocument
    }

    Item {
        id: documentArea

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: sheetTabs.top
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

        // Scrolls with the wheel and the scroll bars, also while the canvas has the
        // input in edit mode
        Flickable {
            id: bgScrollArea

            anchors.fill: parent
            contentWidth: sheetsDocument.documentSize.width
            contentHeight: sheetsDocument.documentSize.height
            boundsBehavior: Flickable.StopAtBounds

            QQC2.ScrollBar.vertical: verticalScrollBar
            QQC2.ScrollBar.horizontal: horizontalScrollBar
        }
        Binding {
            target: controllerFlickable
            property: "contentY"
            value: bgScrollArea.contentY
            when: controllerFlickable.verticalVelocity === 0
        }
        Binding {
            target: controllerFlickable
            property: "contentX"
            value: bgScrollArea.contentX
            when: controllerFlickable.horizontalVelocity === 0
        }
        Binding {
            target: bgScrollArea
            property: "contentY"
            value: controllerFlickable.contentY
            when: bgScrollArea.verticalVelocity === 0
        }
        Binding {
            target: bgScrollArea
            property: "contentX"
            value: controllerFlickable.contentX
            when: bgScrollArea.horizontalVelocity === 0
        }

        Calligra.View {
            id: sheetsCanvas
            anchors.fill: parent
            document: sheetsDocument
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
                        base.navigateMode = false;
                        base.canvasInteractionStarted();
                    }
                }
            }

            Calligra.ViewController {
                id: controllerItem
                view: sheetsCanvas
                flickable: controllerFlickable
                zoom: 1.0
                minimumZoom: 0.25
                maximumZoom: 4.0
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

        ZoomWheelHandler {
            anchors.fill: parent
            flickable: controllerFlickable
            viewController: controllerItem
            onZoomed: base.zoomFits = false
        }
    }

    QQC2.TabBar {
        id: sheetTabs

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        position: QQC2.TabBar.Footer
        currentIndex: sheetsDocument.currentIndex
        visible: count > 0

        Repeater {
            model: sheetsContentModel

            QQC2.TabButton {
                required property int index
                required property string title

                text: title
                width: implicitWidth
                onClicked: {
                    sheetsDocument.currentIndex = index;
                    base.canvasInteractionStarted();
                }
            }
        }
    }
}
