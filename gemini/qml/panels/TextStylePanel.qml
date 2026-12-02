/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick 2.0
import org.kde.kirigami as Kirigami
import "../components"
import org.kde.calligra.gemini

Item {
    property alias zoomLevel: paragraphStyles.zoomLevel;
    property alias document: paragraphStyles.document;
    property alias textEditor: paragraphStyles.textEditor;
    property alias cursorFont: paragraphStyles.cursorFont;
    implicitHeight: Constants.GridHeight * 6;
    implicitWidth: Constants.GridWidth * 2;
    Rectangle {
        anchors.fill: parent;
        color: "white";
        border.color: Kirigami.Theme.backgroundColor;
        border.width: 1;
        opacity: 0.96;
    }
    Rectangle {
        id: titleBar;
        anchors {
            top: parent.top;
            left: parent.left;
            right: parent.right;
        }
        height: Constants.SmallFontSize + 2 * Constants.DefaultMargin;
        color: Kirigami.Theme.backgroundColor;
        Label {
            anchors {
                left: parent.left;
                leftMargin: Constants.DefaultMargin;
                verticalCenter: parent.verticalCenter;
            }
            text: "PARAGRAPH STYLES";
            color: "#5b6573";
            font: Kirigami.Theme.defaultFont;
        }
        Rectangle {
            anchors {
                left: parent.left;
                right: parent.right;
                bottom: parent.bottom;
            }
            height: 1;
            color: "black";
            opacity: 0.5;
        }
    }
    ParagraphStylesModel {
        id: paragraphStyles;
        onCurrentStyleChanged: stylesList.positionViewAtIndex(currentStyle, ListView.Contain);
    }
    ListView {
        id: stylesList;
        anchors {
            top: titleBar.bottom;
            left: parent.left;
            right: parent.right;
            bottom: parent.bottom;
        }
        clip: true;
        model: paragraphStyles;
        delegate: Item {
            width: ListView.view.width;
            height: Constants.GridHeight;
            clip: true;
            Rectangle {
                anchors.fill: parent;
                color: Kirigami.Theme.highlightColor;
                opacity: model.current ? 0.6 : 0;
                Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
            }
            Text {
                anchors {
                    fill: parent;
                    leftMargin: Constants.DefaultMargin;
                }
                text: model.name;
                verticalAlignment: Text.AlignVCenter;
                font: model.font;
            }
            Rectangle {
                anchors.bottom: parent.bottom;
                width: parent.width;
                height: 1;
                color: Kirigami.Theme.backgroundColor;
                opacity: 0.7;
            }
            MouseArea {
                anchors.fill: parent;
                onClicked: paragraphStyles.activate(index);
            }
        }
    }
}
