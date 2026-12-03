// This file is part of the KDE project
// SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
// SPDX-FileCopyrightText: 2021 Carl Schwan <carlschwan@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.ki18n

Kirigami.ScrollablePage {
    id: root

    signal fileSelected(fileName: string)
    signal customDocumentRequested()

    objectName: "WelcomePageWords"
    title: KI18n.i18nc("@title", "Create a Text Document")

    actions: Kirigami.Action {
        text: KI18n.i18nc("@action:button", "Create Custom Document…")
        icon.name: "configure"
        onTriggered: root.customDocumentRequested()
    }

    TemplateGrid {
        mimeType: ApplicationController.wordsMimeType
        model: TemplatesModel {
            templateType: ApplicationController.wordsMimeType
        }
        onTemplateSelected: url => root.fileSelected(url)
    }
}
