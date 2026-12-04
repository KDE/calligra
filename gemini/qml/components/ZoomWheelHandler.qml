// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.calligra as Calligra

Item {
    id: root

    required property Flickable flickable
    required property Calligra.ViewController viewController

    signal zoomed()

    function zoomAt(factor: real, x: real, y: real): void {
        const center = root.mapToItem(root.flickable, x, y);
        const zoom = root.viewController.zoom;
        root.viewController.zoomAroundPoint(zoom * (factor - 1), center.x, center.y);
        root.zoomed();
    }

    PinchHandler {
        target: null
        acceptedDevices: PointerDevice.TouchPad
        onScaleChanged: delta => {
            if (active && delta !== 1) {
                root.zoomAt(delta, centroid.position.x, centroid.position.y);
            }
        }
    }

    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        acceptedModifiers: Qt.ControlModifier
        target: null
        onWheel: event => {
            const steps = event.pixelDelta.y !== 0 ? event.pixelDelta.y / 60 : event.angleDelta.y / 120;
            if (steps === 0) {
                return;
            }
            root.zoomAt(Math.pow(1.1, steps), event.x, event.y);
            event.accepted = true;
        }
    }
}
