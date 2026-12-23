/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import org.kde.calligra.gemini
import org.kde.ki18n

QQC2.ScrollView {
    id: root

    property string title: KI18n.i18nc("@title", "Paragraph Styles")
    property bool showHeading: true
    property alias document: paragraphStyles.document
    property alias textEditor: paragraphStyles.textEditor

    signal styleActivated()

    implicitWidth: Kirigami.Units.gridUnit * 16
    implicitHeight: Kirigami.Units.gridUnit * 20

    ListView {
        id: stylesList

        clip: true
        currentIndex: paragraphStyles.currentStyle
        model: ParagraphStylesModel {
            id: paragraphStyles
        }

        header: root.showHeading ? heading : null

        Component {
            id: heading

            Kirigami.ListSectionHeader {
                width: ListView.view.width
                text: root.title
            }
        }

        delegate: Delegates.RoundedItemDelegate {
            id: delegate

            required property int index
            required property string name
            required property bool current
            required property string fontFamily
            required property bool fontItalic
            required property int fontWeight
            required property bool fontUnderline

            width: ListView.view.width
            highlighted: current

            contentItem: QQC2.Label {
                text: delegate.name
                elide: Text.ElideRight
                font.family: delegate.fontFamily.length > 0 ? delegate.fontFamily : Kirigami.Theme.defaultFont.family
                font.italic: delegate.fontItalic
                font.weight: delegate.fontWeight
                font.underline: delegate.fontUnderline
            }

            onClicked: {
                paragraphStyles.activate(index);
                root.styleActivated();
            }
        }
    }
}
