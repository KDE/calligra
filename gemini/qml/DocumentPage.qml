// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.calligra as Calligra

/**
 * What the document pages have in common.
 */
Item {
    id: root

    property Calligra.Document document
    property Calligra.View canvas
    property Calligra.ViewController viewController
    /// Whether input scrolls the document instead of editing it
    property bool navigateMode: true
    /// Whether dragging scrolls while editing, instead of selecting like a mouse does
    readonly property bool touchEditing: !navigateMode && (Kirigami.Settings.isMobile || Kirigami.Settings.hasTransientTouchInput)
    /// Whether the zoom follows the size of the view
    property bool zoomFits: false

    readonly property bool compactLayout: width < Kirigami.Units.gridUnit * 50
    property QQC2.Drawer thumbnailDrawer
    /// Height of what is shown below the document
    property real footerHeight: 0

    onCompactLayoutChanged: {
        if (!compactLayout && thumbnailDrawer) {
            thumbnailDrawer.close();
        }
    }

    readonly property QtObject textEditor: document ? document.textEditor : null
    readonly property bool loaded: document !== null && document.status === Calligra.DocumentStatus.Loaded
    readonly property real zoom: viewController ? viewController.zoom : 1
    readonly property real minimumZoom: viewController ? viewController.minimumZoom : 1
    readonly property real maximumZoom: viewController ? viewController.maximumZoom : 1

    signal canvasInteractionStarted()
    signal loadingFailed(message: string)
    /// The zoom has to be fitted to the size of the view
    signal fitRequested()

    /// Leave the navigate mode, implemented by each kind of document
    function startEditing(): void {
    }

    function setZoom(value: real): void {
        zoomFits = false;
        viewController.zoom = value;
    }

    function zoomToFit(): void {
        zoomFits = true;
        fitRequested();
    }
}
