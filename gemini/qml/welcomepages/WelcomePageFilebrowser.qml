/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick 2.0
import QtQuick.Controls 2.2 as QtControls
import org.kde.kirigami 2.14 as Kirigami
import org.kde.calligra.gemini
import "../components"
import org.kde.ki18n

Kirigami.ScrollablePage {
    id: base;
    objectName: "WelcomePageFilebrowser";
    signal openFileRequested()
    signal fileSelected(fileName: string)
    title: KI18n.i18nc("@title", "Open From Your Library");
    DocumentListModel { id: textDocumentsModel; filter: DocumentListModel.TextDocumentType; }
    DocumentListModel { id: presentationDocumentsModel; filter: DocumentListModel.PresentationType; }
    DocumentListModel { id: spreadsheetDocumentsModel; filter: DocumentListModel.SpreadsheetType; }
    actions: [
        Kirigami.Action {
            text: KI18n.i18nc("@action:button", "Open Other…");
            icon.name: "document-open";
            onTriggered: base.openFileRequested();
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:button", "Text Documents");
            onTriggered: {
                if (!checked) {
                    docList.model = textDocumentsModel;
                }
            }
            checked: docList.model === textDocumentsModel;
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:button", "Presentations");
            onTriggered: {
                if(!checked) {
                    docList.model = presentationDocumentsModel;
                }
            }
            checked: docList.model === presentationDocumentsModel;
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:button", "Spreadsheets");
            onTriggered: docList.model = spreadsheetDocumentsModel
            checked: docList.model === spreadsheetDocumentsModel;
        }
    ]

    GridView {
        id: docList;
        cellWidth: Math.floor(width/Math.floor(width/(Kirigami.Units.gridUnit * 8 + Kirigami.Units.largeSpacing * 2)))
        cellHeight: cellWidth + Kirigami.Theme.defaultFont.pixelSize
        model: textDocumentsModel;
        delegate: DocumentTile {
            required property var model

            title: model.fileName
            filePath: model.filePath
            onClicked: base.fileSelected(model.filePath)
        }
        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent;
            text: {
                if (docList.model === textDocumentsModel) {
                    return KI18n.i18nc("@info:placeholder", "No text documents");
                } else if (docList.model === presentationDocumentsModel) {
                    return KI18n.i18nc("@info:placeholder", "No presentations");
                }
                return KI18n.i18nc("@info:placeholder", "No spreadsheets");
            }
            explanation: KI18n.i18nc("@info:placeholder %1 is a folder", "Add some to your Documents folder (%1)", docList.model.documentsFolder);
            width: parent.width - (Kirigami.Units.largeSpacing * 4)
            visible: docList.count === 0;
        }
    }
}
