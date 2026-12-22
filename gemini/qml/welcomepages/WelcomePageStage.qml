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

    signal fileSelected(fileName: string)

    objectName: "WelcomePageStage"
    title: KI18n.i18nc("@title", "Pick a Presentation Template")

    TemplateGrid {
        mimeType: ApplicationController.stageMimeType
        model: TemplatesModel {
            templateType: ApplicationController.stageMimeType
        }
        onTemplateSelected: url => root.fileSelected(url)
    }
}
