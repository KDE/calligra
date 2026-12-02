// This file is part of the KDE project
// SPDX-FileCopyrightText: 2019 Dan Leinir Turthra Jensen <admin@leinir.dk>
// SPDX-FileCopyrightText: 2021 Carl Schwan <carlschwan@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick 2.11
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigamiaddons.delegates as Delegates

Delegates.RoundedItemDelegate {
    id: component;
    property string filePath;
    property string imageUrl: "image://recentimage/" + component.filePath;
    property alias title: component.text
    contentItem: ColumnLayout {
        Image {
            id: documentImage;
            source: component.imageUrl;
            fillMode: Image.PreserveAspectFit;
            Layout.fillHeight: true
            Layout.fillWidth: true
            smooth: true;
            asynchronous: true;
            QQC2.BusyIndicator {
                anchors.centerIn: parent
                width: Math.min(documentImage.width, documentImage.height) / 3
                height: width
                running: parent.status === Image.Loading
            }
        }
        QQC2.Label {
            text: component.text
            horizontalAlignment: Text.AlignHCenter;
            verticalAlignment: Text.AlignVCenter;
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
}
