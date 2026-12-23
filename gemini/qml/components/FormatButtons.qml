// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.components as Addons
import org.kde.kirigamiaddons.formcard as FormCard

// A row of icons to toggle a format or choose one
FormCard.AbstractFormDelegate {
    property alias actions: segmentedButton.actions

    background: null
    contentItem: RowLayout {
        Addons.SegmentedButton {
            id: segmentedButton

            Layout.fillWidth: false
            Layout.preferredHeight: Kirigami.Units.gridUnit * 2.5
        }
        Item {
            Layout.fillWidth: true
        }
    }
}
