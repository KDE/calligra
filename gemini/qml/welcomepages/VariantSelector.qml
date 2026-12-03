/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import org.kde.ki18n

QQC2.Dialog {
    id: selector

    property alias model: variants.model
    signal templateSelected(string url)

    parent: QQC2.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(parent.width, Kirigami.Units.gridUnit * 36)
    height: Math.min(parent.height, Kirigami.Units.gridUnit * 24)
    modal: true
    title: KI18n.i18nc("@title:window", "Select a Template Style")
    standardButtons: QQC2.Dialog.Cancel

    contentItem: GridView {
        id: variants
        cellWidth: width / Math.max(1, Math.floor(width / Kirigami.Units.gridUnit * 10))
        cellHeight: Kirigami.Units.gridUnit * 9
        clip: true

        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

        delegate: Delegates.RoundedItemDelegate {
            id: variant

            required property var model

            text: model.text
            onClicked: {
                selector.close()
                if (model.url && !model.url.endsWith("/"))
                    selector.templateSelected(model.url)
            }

            contentItem: ColumnLayout {
                Image {
                    source: variant.model.thumbnail
                    sourceSize: Qt.size(width, height)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                Rectangle {
                    visible: !!variant.model.color
                    color: variant.model.color || "transparent"
                    radius: Kirigami.Units.cornerRadius
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 2
                    Layout.preferredHeight: Kirigami.Units.smallSpacing
                }

                QQC2.Label {
                    text: variant.text
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }
    }
}
