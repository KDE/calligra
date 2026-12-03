// SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates

GridView {
    id: root

    /// The native mime type of the documents made from the templates
    required property string mimeType
    property real tileWidth: Kirigami.Units.gridUnit * 10

    /// Emitted with the file of the picked template or template variant
    signal templateSelected(url: string)

    function activateTemplate(templateFile: string): void {
        if (templateFile === "" || templateFile.endsWith("/")) {
            return;
        }
        // Templates can be in an older format, so tell what they are for
        root.templateSelected("template://" + templateFile + "?mimetype=" + root.mimeType);
    }

    cellWidth: Math.floor(width / Math.max(1, Math.floor(width / (tileWidth + Kirigami.Units.largeSpacing * 2))))
    cellHeight: cellWidth + Kirigami.Theme.defaultFont.pixelSize

    delegate: Delegates.RoundedItemDelegate {
        id: templateDelegate

        required property var model
        readonly property string url: model.url
        readonly property string thumbnail: model.thumbnail ?? ""
        readonly property var variants: model.variants

        text: model.text

        width: GridView.view.cellWidth
        height: GridView.view.cellHeight
        padding: Kirigami.Units.largeSpacing

        onClicked: {
            if (model.variantCount === 0) {
                root.activateTemplate(url);
            } else {
                variantSelector.model = variants;
                variantSelector.open();
            }
        }

        contentItem: ColumnLayout {
            Image {
                source: templateDelegate.thumbnail
                fillMode: Image.PreserveAspectFit
                smooth: true
                Layout.fillHeight: true
                Layout.fillWidth: true

                Rectangle {
                    anchors.fill: parent
                    visible: templateDelegate.thumbnail.length === 0
                    color: templateDelegate.model.color
                    border {
                        width: 1
                        color: Kirigami.Theme.textColor
                    }
                    opacity: 0.4
                }
            }
            Row {
                spacing: Kirigami.Units.largeSpacing
                Layout.preferredHeight: Kirigami.Units.largeSpacing * 2
                Layout.alignment: Qt.AlignHCenter

                Repeater {
                    model: templateDelegate.variants

                    Rectangle {
                        required property var model

                        height: Kirigami.Units.largeSpacing * 2
                        width: height
                        radius: Kirigami.Units.largeSpacing
                        color: model.color
                    }
                }
            }
            QQC2.Label {
                text: templateDelegate.text
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    VariantSelector {
        id: variantSelector
        onTemplateSelected: url => root.activateTemplate(url)
    }
}
