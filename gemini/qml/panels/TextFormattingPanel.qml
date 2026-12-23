// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.components as Addons
import org.kde.kirigamiaddons.formcard as FormCard
import "../components"
import org.kde.calligra.gemini
import org.kde.ki18n

ColumnLayout {
    id: root

    required property TextFormat format
    required property QtObject document

    signal closeRequested()
    /// A format was changed
    signal applied()

    function apply(change: var): void {
        change();
        applied();
    }

    spacing: 0

    property int currentTab: 0

    readonly property Component headerComponent: Component {
        RowLayout {
            spacing: Kirigami.Units.smallSpacing

            QQC2.ToolButton {
                text: KI18n.i18nc("@action:button", "Go Back")
                icon.name: "draw-arrow-back-symbolic"
                display: QQC2.AbstractButton.IconOnly
                Layout.minimumHeight: Kirigami.Units.gridUnit * 2
                Layout.minimumWidth: Kirigami.Units.gridUnit * 2
                visible: stack.depth > 1
                onClicked: stack.pop()

                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                QQC2.ToolTip.text: text
            }

            Kirigami.Heading {
                Layout.fillWidth: true
                level: 2
                text: stack.currentItem?.title ?? ""
                elide: Text.ElideRight
                visible: stack.depth > 1
            }

            Addons.RadioSelector {
                Layout.fillWidth: true
                consistentWidth: true
                visible: stack.depth <= 1
                selectedIndex: root.currentTab
                onSelectedIndexChanged: root.currentTab = selectedIndex
                actions: [
                    Kirigami.Action {
                        text: KI18n.i18nc("@option:radio", "Text")
                    },
                    Kirigami.Action {
                        text: KI18n.i18nc("@option:radio", "Paragraph")
                    }
                ]
            }
        }
    }

    QQC2.StackView {
        id: stack

        Layout.fillWidth: true
        Layout.fillHeight: true
        implicitHeight: Kirigami.Units.gridUnit * 16
        clip: true
        initialItem: formatPage
        Keys.onEscapePressed: event => {
            if (depth > 1) {
                pop();
            } else {
                root.closeRequested();
            }
            event.accepted = true;
        }
    }

    Component {
        id: formatPage

        QQC2.ScrollView {
            id: page

            readonly property string title: KI18n.i18nc("@title", "Format")

            contentWidth: availableWidth
            QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

            StackLayout {
                width: page.availableWidth
                currentIndex: root.currentTab

                ColumnLayout {
                    spacing: 0

                    FormatButtons {
                        actions: [
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Bold")
                                icon.name: "format-text-bold"
                                formatActive: root.format.bold
                                onFormatToggled: active => root.apply(() => root.format.bold = active)
                            },
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Italic")
                                icon.name: "format-text-italic"
                                formatActive: root.format.italic
                                onFormatToggled: active => root.apply(() => root.format.italic = active)
                            },
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Underline")
                                icon.name: "format-text-underline"
                                formatActive: root.format.underline
                                onFormatToggled: active => root.apply(() => root.format.underline = active)
                            },
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Strikethrough")
                                icon.name: "format-text-strikethrough"
                                formatActive: root.format.strikeOut
                                onFormatToggled: active => root.apply(() => root.format.strikeOut = active)
                            }
                        ]
                    }

                    FormCard.FormDelegateSeparator {}

                    FormCard.FormComboBoxDelegate {
                        id: fontFamily

                        text: KI18n.i18nc("@label:listbox", "Font")
                        model: Qt.fontFamilies()
                        displayText: root.format.fontFamily
                        onActivated: index => root.apply(() => root.format.fontFamily = fontFamily.model[index])

                        Binding {
                            target: fontFamily
                            property: "currentIndex"
                            value: fontFamily.model.indexOf(root.format.fontFamily)
                        }
                    }

                    FormCard.FormDelegateSeparator {}

                    FormCard.FormSpinBoxDelegate {
                        id: fontSize

                        label: KI18n.i18nc("@label:spinbox", "Size")
                        from: 1
                        to: 999
                        onValueModified: root.format.fontSize = value

                        Binding {
                            target: fontSize
                            property: "value"
                            value: Math.round(root.format.fontSize)
                        }
                    }

                    FormCard.FormDelegateSeparator {}

                    FormCard.FormColorDelegate {
                        text: KI18n.i18nc("@action:button", "Text Color")
                        color: root.format.textColor
                        onColorChanged: {
                            if (!Qt.colorEqual(color, root.format.textColor)) {
                                root.apply(() => root.format.textColor = color);
                            }
                        }
                    }

                    FormCard.FormDelegateSeparator {}

                    FormCard.FormColorDelegate {
                        text: KI18n.i18nc("@action:button", "Highlight Color")
                        color: root.format.highlightColor
                        onColorChanged: {
                            if (!Qt.colorEqual(color, root.format.highlightColor)) {
                                root.apply(() => root.format.highlightColor = color);
                            }
                        }
                    }

                    FormCard.FormDelegateSeparator {
                        visible: root.format.highlightColor.a > 0
                    }

                    FormCard.FormButtonDelegate {
                        text: KI18n.i18nc("@action:button", "Remove Highlight")
                        icon.name: "edit-clear"
                        visible: root.format.highlightColor.a > 0
                        onClicked: root.apply(() => root.format.highlightColor = "transparent")
                    }
                }

                ColumnLayout {
                    spacing: 0

                    FormCard.FormButtonDelegate {
                        text: KI18n.i18nc("@action:button", "Paragraph Styles")
                        icon.name: "draw-text"
                        onClicked: stack.push(stylesPage)
                    }

                    FormCard.FormDelegateSeparator {}

                    FormatButtons {
                        actions: [
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Align Left")
                                icon.name: "format-justify-left"
                                formatActive: root.format.alignment === TextFormat.AlignLeft
                                onFormatToggled: root.apply(() => root.format.alignment = TextFormat.AlignLeft)
                            },
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Align Center")
                                icon.name: "format-justify-center"
                                formatActive: root.format.alignment === TextFormat.AlignCenter
                                onFormatToggled: root.apply(() => root.format.alignment = TextFormat.AlignCenter)
                            },
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Align Right")
                                icon.name: "format-justify-right"
                                formatActive: root.format.alignment === TextFormat.AlignRight
                                onFormatToggled: root.apply(() => root.format.alignment = TextFormat.AlignRight)
                            },
                            FormatAction {
                                text: KI18n.i18nc("@action:button", "Justify")
                                icon.name: "format-justify-fill"
                                formatActive: root.format.alignment === TextFormat.AlignJustify
                                onFormatToggled: root.apply(() => root.format.alignment = TextFormat.AlignJustify)
                            }
                        ]
                    }

                    FormCard.FormDelegateSeparator {}

                    FormatButtons {
                        actions: [
                            Kirigami.Action {
                                text: KI18n.i18nc("@action:button", "Decrease Indent")
                                icon.name: "format-indent-less"
                                displayHint: Kirigami.DisplayHint.IconOnly
                                onTriggered: root.apply(() => root.format.decreaseIndent())
                            },
                            Kirigami.Action {
                                text: KI18n.i18nc("@action:button", "Increase Indent")
                                icon.name: "format-indent-more"
                                displayHint: Kirigami.DisplayHint.IconOnly
                                onTriggered: root.apply(() => root.format.increaseIndent())
                            }
                        ]
                    }

                    Repeater {
                        model: [
                            { value: TextFormat.NoList, label: KI18n.i18nc("@option:radio list style", "No List") },
                            { value: TextFormat.BulletList, label: KI18n.i18nc("@option:radio list style", "• Bullets") },
                            { value: TextFormat.DashList, label: KI18n.i18nc("@option:radio list style", "- Dashes") },
                            { value: TextFormat.NumberedList, label: KI18n.i18nc("@option:radio list style", "1. Numbers") },
                            { value: TextFormat.LetteredList, label: KI18n.i18nc("@option:radio list style", "A. Letters") }
                        ]

                        delegate: ColumnLayout {
                            id: listStyleItem

                            required property var modelData

                            Layout.fillWidth: true
                            spacing: 0

                            FormCard.FormDelegateSeparator {}

                            FormCard.FormRadioDelegate {
                                id: listStyleDelegate

                                text: listStyleItem.modelData.label
                                onClicked: root.apply(() => root.format.listStyle = listStyleItem.modelData.value)

                                Binding {
                                    target: listStyleDelegate
                                    property: "checked"
                                    value: root.format.listStyle === listStyleItem.modelData.value
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Component {
        id: stylesPage

        TextStylePanel {
            title: KI18n.i18nc("@title", "Paragraph Styles")
            showHeading: false
            document: root.document
            textEditor: root.format.textEditor
            onStyleActivated: root.applied()
        }
    }
}
