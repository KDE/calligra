// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.components as Addons

/**
 * Tools for the current selection, within reach of the thumb and above the virtual keyboard.
 */
QQC2.Control {
    id: root

    property list<T.Action> actions

    topPadding: Kirigami.Units.smallSpacing
    leftPadding: Kirigami.Units.smallSpacing
    rightPadding: Kirigami.Units.smallSpacing
    bottomPadding: Kirigami.Units.smallSpacing
    background: Rectangle {
        color: Kirigami.Theme.backgroundColor
    }

    contentItem: Addons.FloatingToolBar {
        contentItem: Kirigami.ActionToolBar {
            actions: root.actions
            alignment: Qt.AlignHCenter
            display: QQC2.Button.IconOnly
        }
    }
}
