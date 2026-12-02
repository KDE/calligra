// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami

// Checkable action whose checked state follows formatActive
Kirigami.Action {
    id: root

    property bool formatActive

    signal formatToggled(bool active)

    checkable: true
    checked: formatActive
    displayHint: Kirigami.DisplayHint.IconOnly
    onTriggered: {
        formatToggled(checked);
        checked = Qt.binding(() => root.formatActive);
    }
}
