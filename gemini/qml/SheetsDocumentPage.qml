// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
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

    // Give the keyboard back to the cells
    function focusCanvas(): void {
        sheetsCanvas.forceActiveFocus();
    }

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

    CellInput {
        id: cellInput
    }

    QQC2.ToolBar {
        id: formulaBar

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
        visible: base.loaded

        contentItem: RowLayout {
            spacing: Kirigami.Units.smallSpacing

            QQC2.TextField {
                id: cellNameField

                Layout.preferredWidth: Kirigami.Units.gridUnit * 5
                enabled: cellInput.active
                text: cellInput.cellName
                horizontalAlignment: TextInput.AlignHCenter
                Accessible.name: KI18n.i18nc("@label:textbox", "Cell")
                QQC2.ToolTip.text: KI18n.i18nc("@info:tooltip", "Type a cell, such as B5, to go to it")
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                onAccepted: {
                    if (!cellInput.goToCell(text)) {
                        text = Qt.binding(() => cellInput.cellName);
                    }
                    base.focusCanvas();
                }
                Keys.onEscapePressed: {
                    text = Qt.binding(() => cellInput.cellName);
                    base.focusCanvas();
                }
            }

            QQC2.Label {
                text: KI18n.i18nc("@label formula bar, short for function", "fx")
                font.italic: true
                Accessible.ignored: true
            }

            QQC2.TextField {
                id: cellContentField

                Layout.fillWidth: true
                enabled: cellInput.active
                readOnly: cellInput.readOnly
                text: cellInput.text
                placeholderText: KI18n.i18nc("@info:placeholder", "Cell contents or formula")
                Accessible.name: KI18n.i18nc("@label:textbox", "Cell contents")

                onAccepted: {
                    cellInput.apply(text);
                    text = Qt.binding(() => cellInput.text);
                    base.focusCanvas();
                }
                Keys.onEscapePressed: {
                    text = Qt.binding(() => cellInput.text);
                    base.focusCanvas();
                }
            }
        }
    }

    Item {
        id: documentArea

        anchors {
            top: formulaBar.visible ? formulaBar.bottom : parent.top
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
                    controllerItem.zoomAroundPoint(controllerItem.zoom * (pinch.scale / pinch.previousScale - 1), center.x, center.y);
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
