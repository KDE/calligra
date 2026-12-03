// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.ki18n

Kirigami.ScrollablePage {
    id: root

    signal fileSelected(fileName: string)

    objectName: "WelcomePageSheets"
    title: KI18n.i18nc("@title", "Create a Spreadsheet")

    actions: Kirigami.Action {
        text: KI18n.i18nc("@action:button", "Empty Spreadsheet")
        icon.name: "document-new"
        onTriggered: root.fileSelected("newfile:///?mimetype=" + ApplicationController.sheetsMimeType)
    }

    TemplateGrid {
        mimeType: ApplicationController.sheetsMimeType
        model: TemplatesModel {
            templateType: ApplicationController.sheetsMimeType
        }
        onTemplateSelected: url => root.fileSelected(url)
    }
}
