// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import "../components"
import org.kde.calligra.gemini
import org.kde.ki18n

QQC2.ScrollView {
    id: root

    required property ShapeFormat format

    /// A format was changed
    signal applied()

    function apply(change: var): void {
        change();
        applied();
    }

    readonly property Component headerComponent: Component {
        Kirigami.Heading {
            level: 2
            text: KI18n.i18nc("@title", "Shape")
            elide: Text.ElideRight
        }
    }

    implicitWidth: Kirigami.Units.gridUnit * 16
    contentWidth: availableWidth
    QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

    ColumnLayout {
        width: root.availableWidth
        spacing: 0
        enabled: root.format.hasSelection

        FormatButtons {
            actions: [
                Kirigami.Action {
                    text: KI18n.i18nc("@action:button", "Bring to Front")
                    icon.name: "object-order-front"
                    displayHint: Kirigami.DisplayHint.IconOnly
                    onTriggered: root.apply(() => root.format.bringToFront())
                },
                Kirigami.Action {
                    text: KI18n.i18nc("@action:button", "Raise")
                    icon.name: "object-order-raise"
                    displayHint: Kirigami.DisplayHint.IconOnly
                    onTriggered: root.apply(() => root.format.raise())
                },
                Kirigami.Action {
                    text: KI18n.i18nc("@action:button", "Lower")
                    icon.name: "object-order-lower"
                    displayHint: Kirigami.DisplayHint.IconOnly
                    onTriggered: root.apply(() => root.format.lower())
                },
                Kirigami.Action {
                    text: KI18n.i18nc("@action:button", "Send to Back")
                    icon.name: "object-order-back"
                    displayHint: Kirigami.DisplayHint.IconOnly
                    onTriggered: root.apply(() => root.format.sendToBack())
                }
            ]
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormColorDelegate {
            text: KI18n.i18nc("@action:button", "Fill Color")
            color: root.format.fillColor.valid ? root.format.fillColor : "transparent"
            onColorChanged: {
                if (color.a > 0 && !Qt.colorEqual(color, root.format.fillColor)) {
                    root.apply(() => root.format.fillColor = color);
                }
            }
        }

        FormCard.FormDelegateSeparator {
            visible: root.format.fillColor.valid
        }

        FormCard.FormButtonDelegate {
            text: KI18n.i18nc("@action:button", "Remove Fill")
            icon.name: "edit-clear"
            visible: root.format.fillColor.valid
            onClicked: root.apply(() => root.format.removeFill())
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormColorDelegate {
            text: KI18n.i18nc("@action:button", "Outline Color")
            color: root.format.strokeColor.valid ? root.format.strokeColor : "transparent"
            onColorChanged: {
                if (color.a > 0 && !Qt.colorEqual(color, root.format.strokeColor)) {
                    root.apply(() => root.format.strokeColor = color);
                }
            }
        }

        FormCard.FormDelegateSeparator {
            visible: root.format.strokeColor.valid
        }

        FormCard.FormButtonDelegate {
            text: KI18n.i18nc("@action:button", "Remove Outline")
            icon.name: "edit-clear"
            visible: root.format.strokeColor.valid
            onClicked: root.apply(() => root.format.removeStroke())
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormSwitchDelegate {
            id: shadowSwitch

            text: KI18n.i18nc("@option:check", "Shadow")
            onToggled: root.apply(() => root.format.shadow = checked)

            Binding {
                target: shadowSwitch
                property: "checked"
                value: root.format.shadow
            }
        }

        FormCard.FormDelegateSeparator {}

        FormCard.AbstractFormDelegate {
            background: null
            contentItem: ImageToolsPanel {
                shapeFormat: root.format
            }
        }
    }
}
