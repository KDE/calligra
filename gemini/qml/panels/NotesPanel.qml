/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick 2.0
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "../components"
import "notespanelpages"
import org.kde.calligra.gemini

Item {
    id: base;
    property QtObject canvas: null;
    implicitHeight: Constants.GridHeight * 8;
    implicitWidth: Constants.GridWidth * 3;
    Rectangle {
        anchors.fill: parent;
        color: "white";
        border.color: Kirigami.Theme.backgroundColor;
        border.width: 1;
        opacity: 0.96;
    }

    QQC2.StackView {
        id: notesPageStack;
        property string customNoteTitleText;
        anchors.fill: parent;
        initialItem: mainView;
    }
    Component { id: mainView; NotesPanelMain { canvas: base.canvas; } }
    Component { id: summaryView; NotesPanelSummary { canvas: base.canvas; } }
    Component { id: customNoteView; NotesPanelAddCustom { canvas: base.canvas; titleText: notesPageStack.customNoteTitleText; } }
}
