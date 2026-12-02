// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.calligra as Calligra

// Page or slide preview, scaled to fit while keeping its aspect ratio
Item {
    id: root

    property var image

    Calligra.ImageDataItem {
        id: imageItem

        readonly property real aspectRatio: imageItem.implicitHeight > 0 ? imageItem.implicitWidth / imageItem.implicitHeight : 1

        anchors.centerIn: parent
        width: Math.min(root.width, root.height * imageItem.aspectRatio)
        height: imageItem.width / imageItem.aspectRatio
        data: root.image
    }

    Rectangle {
        anchors.fill: imageItem
        color: "transparent"
        border.width: 1
        border.color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.2)
    }
}
