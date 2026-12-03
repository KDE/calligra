/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick 2.0
import org.kde.calligra.gemini
import org.kde.kirigami 2.14 as Kirigami
import "../components"
import org.kde.ki18n

Kirigami.ScrollablePage {
    id: base;
    objectName: "WelcomePageRecent";
    signal openFileRequested()
    signal fileSelected(fileName: string)
    title: KI18n.i18nc("@title", "Recent Documents")
    actions:Kirigami.Action {
        text: KI18n.i18nc("@action:button", "Open Other…");
        icon.name: "document-open";
        onTriggered: base.openFileRequested();
    }

    GridView {
        id: docList;
        cellWidth: Math.floor(width/Math.floor(width/(Kirigami.Units.gridUnit * 8 + Kirigami.Units.largeSpacing * 2)))
        cellHeight: cellWidth + Kirigami.Theme.defaultFont.pixelSize
        model: RecentFilesModel { recentFileManager: RecentFileManager; }
        delegate: DocumentTile {
            required property var model

            filePath: model.url
            imageUrl: model.image
            title: model.text
            onClicked: base.fileSelected(model.url)
        }
        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent;
            text: KI18n.i18nc("@info:placeholder", "No recent documents");
            explanation: KI18n.i18nc("@info:placeholder", "Documents you open will show up here");
            width: parent.width - (Kirigami.Units.largeSpacing * 4)
            visible: docList.count === 0;
        }
    }
}
