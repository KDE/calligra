// This file is part of the KDE project
// SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
// SPDX-FileCopyrightText: 2021 Carl Schwan <carlschwan@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.ki18n

Kirigami.ScrollablePage {
    id: root

    property bool showClassicModel: true

    signal fileSelected(fileName: string)

    objectName: "WelcomePageStage"
    title: KI18n.i18nc("@title", "Pick a Presentation Template")

    actions: [
        Kirigami.Action {
            text: KI18n.i18nc("@option:radio slide format", "Classic")
            checkable: true
            checked: root.showClassicModel
            onTriggered: root.showClassicModel = true
        },
        Kirigami.Action {
            text: KI18n.i18nc("@option:radio slide format", "Wide")
            checkable: true
            checked: !root.showClassicModel
            onTriggered: root.showClassicModel = false
        }
    ]

    TemplatesModel {
        id: wideTemplates
        templateType: ApplicationController.stageMimeType
        showWide: true
    }
    TemplatesModel {
        id: classicTemplates
        templateType: ApplicationController.stageMimeType
        showWide: false
    }

    TemplateGrid {
        mimeType: ApplicationController.stageMimeType
        tileWidth: Kirigami.Units.gridUnit * 14
        cellHeight: cellWidth - Kirigami.Units.gridUnit * 6 + Kirigami.Theme.defaultFont.pixelSize
        model: root.showClassicModel ? classicTemplates : wideTemplates
        onTemplateSelected: url => root.fileSelected(url)
    }
}
