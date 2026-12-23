// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.calligra as Calligra

/**
 * Gestures over a canvas: dragging scrolls and pinching zooms. While editing with touch,
 * tapping also clicks on the canvas, and dragging after a long press selects.
 */
PinchArea {
    id: root

    required property Flickable flickable
    required property Calligra.ViewController viewController
    required property Calligra.View canvas
    /// Whether taps go to the canvas
    property bool editing: false
    /// Whether a long press selects the word below it
    property bool selectWords: false
    /// Returns whether dragging from a point moves something on the canvas, instead of scrolling
    property var movesAt: point => false

    signal interactionStarted()
    signal zoomed()
    signal editRequested(position: point)
    /// The canvas was tapped while editing
    signal tapped()

    x: flickable.contentX
    y: flickable.contentY
    width: flickable.width
    height: flickable.height

    onPinchStarted: interactionStarted()
    onPinchUpdated: pinch => {
        const center = mapToItem(flickable, pinch.center.x, pinch.center.y);
        viewController.zoomAroundPoint(viewController.zoom * (pinch.scale / pinch.previousScale - 1), center.x, center.y);
        zoomed();
    }
    onPinchFinished: flickable.returnToBounds()

    MouseArea {
        id: mouseArea

        property bool selecting: false
        /// The canvas already got the press and release of this tap
        property bool delivered: false

        function canvasPoint(mouse: var): point {
            return mapToItem(root.canvas, mouse.x, mouse.y);
        }

        anchors.fill: parent
        // Keeps the flickable from scrolling
        preventStealing: selecting

        onPressed: mouse => {
            delivered = false;
            if (root.editing && root.movesAt(canvasPoint(mouse))) {
                selecting = true;
                delivered = true;
                root.canvas.beginSelection(canvasPoint(mouse), false);
            }
        }
        onClicked: mouse => {
            root.interactionStarted();
            if (root.editing && !delivered) {
                root.canvas.click(canvasPoint(mouse));
                root.tapped();
            }
        }
        onDoubleClicked: mouse => {
            if (delivered) {
                return;
            }
            if (root.editing) {
                root.canvas.click(canvasPoint(mouse));
                root.tapped();
            } else {
                root.editRequested(canvasPoint(mouse));
            }
        }
        onPressAndHold: mouse => {
            if (root.editing && !selecting) {
                selecting = true;
                root.canvas.beginSelection(canvasPoint(mouse), root.selectWords);
            }
        }
        onPositionChanged: mouse => {
            if (selecting) {
                root.canvas.extendSelection(canvasPoint(mouse));
            }
        }
        onReleased: mouse => {
            if (selecting) {
                selecting = false;
                root.canvas.endSelection(canvasPoint(mouse));
            }
        }
        onCanceled: {
            if (selecting) {
                selecting = false;
                root.canvas.endSelection(mapToItem(root.canvas, mouseX, mouseY));
            }
        }
    }
}
