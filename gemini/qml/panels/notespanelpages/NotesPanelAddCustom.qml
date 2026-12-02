/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick 2.0
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "../../components"
import org.kde.calligra.gemini

Item {
    id: base;
    property QtObject canvas: null;
    property string titleText;
    Rectangle {
        id: titleBar;
        anchors {
            top: parent.top;
            left: parent.left;
            right: parent.right;
        }
        height: Constants.GridHeight;
        color: Kirigami.Theme.backgroundColor;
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
        QQC2.Button {
            anchors {
                left: parent.left;
                leftMargin: Constants.DefaultMargin;
                verticalCenter: parent.verticalCenter;
            }
            height: parent.height - Constants.DefaultMargin * 2;
            width: height;
            icon.name: "go-previous";
            onClicked: notesPageStack.pop();
        }
        QQC2.Button {
            anchors {
                right: parent.right;
                rightMargin: Constants.DefaultMargin;
                verticalCenter: parent.verticalCenter;
            }
            height: parent.height - Constants.DefaultMargin * 2;
            width: height;
            icon.name: "dialog-ok";
            enabled: noteText.text !== "";
            onClicked: {
                base.canvas.addNote(noteText.text, colorModel.actualSelectedColor, Qt.resolvedUrl("../../assets/intel-Words-Note-Circle-%1.svg".arg(colorModel.selectedColor)));
                toolManager.requestToolChange("InteractionTool");
                viewLoader.item.navigateMode = false;
                notesPageStack.pop();
            }
        }
        Label {
            anchors {
                left: parent.left;
                right: parent.right;
                verticalCenter: parent.verticalCenter;
            }
            text: base.titleText;
            color: "#5b6573";
            font.pixelSize: Constants.SmallFontSize
            font.bold: true;
            horizontalAlignment: Text.AlignHCenter;
        }
    }
    Item {
        id: labelContainer;
        anchors {
            top: titleBar.bottom;
            left: parent.left;
            right: parent.right;
        }
        height: titleText === "ADD CUSTOM NOTE" ? Constants.GridHeight : 0;
        clip: true;
        Label {
            anchors {
                verticalCenter: parent.verticalCenter;
                left: parent.left;
                leftMargin: Constants.DefaultMargin;
            }
            text: "Label:";
            color: "#5b6573";
        }
        Row {
            anchors {
                right: parent.right;
                rightMargin: Constants.DefaultMargin;
                verticalCenter: parent.verticalCenter;
            }
            spacing: Constants.DefaultMargin;
            ListModel {
                id: colorModel;
                property string selectedColor: "Green";
                property string actualSelectedColor: "#29b618";
                ListElement { color: "Red"; actualColor: "#fd5134"; selected: false; }
                ListElement { color: "Yellow"; actualColor: "#ffb20c"; selected: true; }
                ListElement { color: "Green"; actualColor: "#29b618"; selected: false; }
            }
            Repeater {
                model: colorModel;
                Kirigami.Icon {
                    height: Constants.GridHeight / 2;
                    width: height;
                    source: Qt.resolvedUrl("../../assets/intel-Words-Note-Circle-%1.svg".arg(model.color));


                    Kirigami.Icon {
                        anchors.fill: parent;
                        opacity: model.selected ? 1 : 0;
                        Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
                        source: "emblem-ok";


                    }
                    MouseArea {
                        anchors.fill: parent;
                        onClicked: {
                            colorModel.setProperty(0, "selected", index === 0);
                            colorModel.setProperty(1, "selected", index === 1);
                            colorModel.setProperty(2, "selected", index === 2);
                            colorModel.selectedColor = model.color;
                            colorModel.actualSelectedColor = model.actualColor;
                        }
                    }
                }
            }
        }
    }
    Item {
        anchors {
            top: labelContainer.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        Label {
            anchors {
                top: noteText.top;
                left: noteText.left;
            }
            opacity: noteText.text === "" ? 0.6 : 0;
            Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
            text: "Tap to enter your note";
            font: noteText.font;
            color: "#5b6573";
        }
        TextEdit {
            id: noteText;
            anchors {
                fill: parent;
                margins: Constants.DefaultMargin;
            }
            font: Kirigami.Theme.defaultFont;
            color: "#5b6573";
        }
    }
}
