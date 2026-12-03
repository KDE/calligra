/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.ki18n

RowLayout {
    id: root

    required property ShapeFormat shapeFormat

    spacing: Kirigami.Units.smallSpacing

    Kirigami.Icon {
        source: "edit-opacity"
        implicitWidth: Kirigami.Units.iconSizes.smallMedium
        implicitHeight: Kirigami.Units.iconSizes.smallMedium
    }
    QQC2.Slider {
        id: opacitySlider

        from: 0
        to: 100
        stepSize: 1
        // One undo step per change, not one per mouse move
        live: false
        value: Math.round(root.shapeFormat.opacity * 100)
        enabled: root.shapeFormat.hasSelection
        Accessible.name: KI18n.i18nc("@label:slider", "Opacity")
        Layout.preferredWidth: Kirigami.Units.gridUnit * 10
        onMoved: root.shapeFormat.opacity = value / 100
    }
    QQC2.Label {
        text: KI18n.i18nc("@info opacity in percent", "%1%", Math.round(opacitySlider.valueAt(opacitySlider.position)))
        horizontalAlignment: Text.AlignRight
        Layout.minimumWidth: Kirigami.Units.gridUnit * 2.5
    }
}
