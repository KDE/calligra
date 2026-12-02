/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick 2.0
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "../components"
import org.kde.calligra.gemini

Item {
    property QtObject canvas: null;
    Connections {
        target: canvas;
        onShapeTransparencyChanged: transparencySlider.value = 100 - (100 * canvas.shapeTransparency);
    }
    implicitHeight: Constants.GridHeight * 4 + 2 * Constants.DefaultMargin;
    implicitWidth: Constants.GridWidth * 3;
    Item {
        id: titleBar;
        clip: true;
        anchors {
            top: parent.top;
            left: parent.left;
            right: parent.right;
        }
        height: Constants.GridHeight;
        Item {
            anchors.fill: parent;
            clip: true;
            Rectangle {
                anchors {
                    fill: parent;
                    bottomMargin: -(Constants.DefaultMargin + 1);
                    rightMargin: 1;
                }
                radius: Constants.DefaultMargin;
                color: Kirigami.Theme.backgroundColor;
                opacity: 0.96
                border.width: 1;
                border.color: Kirigami.Theme.backgroundColor;
            }
        }
        Label {
            anchors {
                left: parent.left;
                leftMargin: Constants.DefaultMargin * 2;
                verticalCenter: parent.verticalCenter;
            }
            text: "IMAGE TOOLS";
            color: Kirigami.Theme.textColor;
            font: Kirigami.Theme.defaultFont;
        }
        Row {
            anchors {
                right: parent.right;
                rightMargin: Constants.DefaultMargin;
                verticalCenter: parent.verticalCenter;
            }
            height: parent.height - Constants.DefaultMargin * 2;
            spacing: Constants.DefaultMargin;
            QQC2.Button {
                icon.name: "document-open";
                height: parent.height; width: height;
            }
            QQC2.Button {
                icon.name: "image-auto-adjust";
                height: parent.height; width: height;
            }
            QQC2.Button {
                icon.name: "transform-crop";
                height: parent.height; width: height;
            }
            QQC2.Button {
                icon.name: "image-adjust";
                height: parent.height; width: height;
                checked: true;
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter;
                    anchors.top: parent.bottom;
                    height: Constants.DefaultMargin * 2;
                    width: height;
                    color: Kirigami.Theme.backgroundColor;
                    rotation: 45;
                    opacity: parent.checked ? 0.96 : 0;
                    Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
                }
            }
        }
    }
    Item {
        anchors.fill: contentsColumn;
        clip: true;
        Rectangle {
            anchors {
                fill: parent;
                topMargin: -(Constants.DefaultMargin + 1);
                rightMargin: 1;
            }
            radius: Constants.DefaultMargin;
            color: Kirigami.Theme.backgroundColor;
            border.color: Kirigami.Theme.backgroundColor;
            border.width: 1;
            opacity: 0.96;
        }
    }
    Column {
        id: contentsColumn;
        anchors {
            top: titleBar.bottom;
            left: parent.left;
            right: parent.right;
            bottom: parent.bottom;
        }
        Item {
            width: parent.width;
            height: Constants.GridHeight;
            Kirigami.Icon {
                id: brightnessLabel;
                anchors {
                    left: parent.left;
                    top: parent.top;
                    margins: Constants.DefaultMargin;
                }
                height: parent.height - Constants.DefaultMargin * 2;
                width: height;
                source: "adjust-brightness";


            }
            QQC2.Slider {
                to: 100
                stepSize: 1
                id: brightnessSlider;
                anchors {
                    verticalCenter: parent.verticalCenter;
                    left: brightnessLabel.right;
                    right: brightnessValue.left;
                    margins: Constants.DefaultMargin;
                }
                height: Constants.GridHeight - Constants.DefaultMargin * 4;
                Component.onCompleted: value = 50;
            }
            Label {
                id: brightnessValue;
                anchors {
                    verticalCenter: parent.verticalCenter;
                    right: parent.right;
                    margins: Constants.DefaultMargin;
                }
                height: parent.height - Constants.DefaultMargin * 2;
                width: height;
                color: Kirigami.Theme.textColor;
                font: Kirigami.Theme.defaultFont;
                text: brightnessSlider.value - 50;
            }
        }
        Rectangle { height: 1; width: parent.width; color: "black"; opacity: 0.5; }
        Item {
            width: parent.width;
            height: Constants.GridHeight;
            Kirigami.Icon {
                id: contrastLabel;
                anchors {
                    left: parent.left;
                    top: parent.top;
                    margins: Constants.DefaultMargin;
                }
                height: parent.height - Constants.DefaultMargin * 2;
                width: height;
                source: "adjust-contrast";


            }
            QQC2.Slider {
                to: 100
                stepSize: 1
                id: contrastSlider;
                anchors {
                    verticalCenter: parent.verticalCenter;
                    left: contrastLabel.right;
                    right: contrastValue.left;
                    margins: Constants.DefaultMargin;
                }
                height: Constants.GridHeight - Constants.DefaultMargin * 4;
                Component.onCompleted: value = 50;
            }
            Label {
                id: contrastValue;
                anchors {
                    verticalCenter: parent.verticalCenter;
                    right: parent.right;
                    margins: Constants.DefaultMargin;
                }
                height: parent.height - Constants.DefaultMargin * 2;
                width: height;
                color: Kirigami.Theme.textColor;
                font: Kirigami.Theme.defaultFont;
                text: contrastSlider.value - 50;
            }
        }
        Rectangle { height: 1; width: parent.width; color: "black"; opacity: 0.5; }
        Item {
            width: parent.width;
            height: Constants.GridHeight;
            Kirigami.Icon {
                id: transparencyLabel;
                anchors {
                    left: parent.left;
                    top: parent.top;
                    margins: Constants.DefaultMargin;
                }
                height: parent.height - Constants.DefaultMargin * 2;
                width: height;
                source: "opacity";


            }
            QQC2.Slider {
                to: 100
                stepSize: 1
                id: transparencySlider;
                anchors {
                    verticalCenter: parent.verticalCenter;
                    left: transparencyLabel.right;
                    right: transparencyValue.left;
                    margins: Constants.DefaultMargin;
                }
                height: Constants.GridHeight - Constants.DefaultMargin * 4;

                Component.onCompleted: value = 100;
                onValueChanged: { if(canvas) { canvas.shapeTransparency = (100 - value) / 100; } }
            }
            Label {
                id: transparencyValue;
                anchors {
                    verticalCenter: parent.verticalCenter;
                    right: parent.right;
                    margins: Constants.DefaultMargin;
                }
                height: parent.height - Constants.DefaultMargin * 2;
                width: height;
                color: Kirigami.Theme.textColor;
                font: Kirigami.Theme.defaultFont;
                text: transparencySlider.value + "%";
            }
        }
    }
}
