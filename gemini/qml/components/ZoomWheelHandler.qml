// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.calligra as Calligra

// Zooms the document with Ctrl+wheel, around the mouse pointer
Item {
    id: root

    required property Flickable flickable
    required property Calligra.ViewController viewController

    signal zoomed()

    WheelHandler {
        acceptedModifiers: Qt.ControlModifier
        target: null
        onWheel: event => {
            const steps = event.angleDelta.y / 120;
            if (steps === 0) {
                return;
            }
            const center = root.mapToItem(root.flickable, event.x, event.y);
            const zoom = root.viewController.zoom;
            root.viewController.zoomAroundPoint(zoom * (Math.pow(1.1, steps) - 1), center.x, center.y);
            root.zoomed();
            event.accepted = true;
        }
    }
}
