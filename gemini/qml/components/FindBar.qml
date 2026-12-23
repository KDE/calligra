// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.ki18n

QQC2.ToolBar {
    id: root

    required property DocumentSearch search

    signal closeRequested()

    function focusSearchField(): void {
        searchField.forceActiveFocus();
        searchField.selectAll();
    }

    // Only highlight the matches while the bar is shown
    onVisibleChanged: {
        if (search) {
            search.text = visible ? searchField.text : "";
        }
    }

    contentItem: RowLayout {
        spacing: Kirigami.Units.smallSpacing

        Kirigami.SearchField {
            id: searchField

            placeholderText: KI18n.i18nc("@info:placeholder", "Find in document…")
            autoAccept: true
            delaySearch: true
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 20

            onAccepted: {
                if (root.search.text === text) {
                    root.search.findNext();
                } else {
                    root.search.text = text;
                }
            }
            Keys.onReturnPressed: event => {
                if (event.modifiers & Qt.ShiftModifier) {
                    root.search.findPrevious();
                } else {
                    event.accepted = false;
                }
            }
            Keys.onEscapePressed: root.closeRequested()
        }

        QQC2.ToolButton {
            icon.name: "go-up"
            text: KI18n.i18nc("@action:button", "Previous Match")
            display: QQC2.AbstractButton.IconOnly
            enabled: root.search.matchCount > 0
            onClicked: root.search.findPrevious()

            QQC2.ToolTip.text: text
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
        QQC2.ToolButton {
            icon.name: "go-down"
            text: KI18n.i18nc("@action:button", "Next Match")
            display: QQC2.AbstractButton.IconOnly
            enabled: root.search.matchCount > 0
            onClicked: root.search.findNext()

            QQC2.ToolTip.text: text
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
        QQC2.Label {
            text: {
                if (root.search.matchCount > 0) {
                    return KI18n.i18nc("@info %1 is the current match, %2 the number of matches", "%1 of %2", root.search.currentMatch, root.search.matchCount);
                }
                return root.search.text.length > 0 ? KI18n.i18nc("@info", "No matches") : "";
            }
        }
        QQC2.ToolButton {
            text: KI18n.i18nc("@option:check", "Match Case")
            visible: root.width >= Kirigami.Units.gridUnit * 30
            checkable: true
            checked: root.search.caseSensitive
            onToggled: root.search.caseSensitive = checked
        }
        Item {
            visible: root.width >= Kirigami.Units.gridUnit * 30
            Layout.fillWidth: true
        }
        QQC2.ToolButton {
            icon.name: "dialog-close"
            text: KI18n.i18nc("@action:button", "Close")
            display: QQC2.AbstractButton.IconOnly
            onClicked: root.closeRequested()

            QQC2.ToolTip.text: text
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
    }
}
