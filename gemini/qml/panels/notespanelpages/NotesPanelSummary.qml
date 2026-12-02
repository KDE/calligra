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
    Item {
        id: summaryView;
        anchors {
            top: parent.top;
            left: parent.left;
            right: parent.right;
            bottom: finalNote.top;
        }
        Rectangle {
            id: summaryTitleBar;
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
            Label {
                anchors {
                    left: parent.left;
                    right: parent.right;
                    verticalCenter: parent.verticalCenter;
                }
                text: "NOTE SUMMARY";
                color: "#5b6573";
                font.pixelSize: Constants.SmallFontSize
                font.bold: true;
                horizontalAlignment: Text.AlignHCenter;
            }
        }
        Item {
            id: notesSummary;
            anchors {
                top: summaryTitleBar.bottom;
                left: parent.left;
                right: parent.right;
                bottom: parent.bottom;
            }
            ListView {
                id: notesSummaryList;
                anchors.fill: parent;
                model: (base.canvas !== null) ? base.canvas.notes : null;
                clip: true;
                delegate: Item {
                    height: {
                        if(model.expanded) {
                            return model.firstOfThisColor ? Constants.GridHeight * 2: Constants.GridHeight;
                        }
                        else {
                            return model.firstOfThisColor ? Constants.GridHeight : 0;
                        }
                    }
                    width: notesSummaryList.width;
                    Behavior on height { PropertyAnimation { duration: Constants.AnimationDuration; } }
                    Image {
                        id: colorImg;
                        anchors {
                            left: parent.left;
                            top: parent.top;
                            margins: Constants.DefaultMargin;
                        }
                        height: model.firstOfThisColor ? Constants.GridHeight - Constants.DefaultMargin : 0;
                        width: height;
                        opacity: height > 0 ? 1 : 0;
                        Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
                        source: Qt.resolvedUrl("../../assets/intel-Words-Note-Circle-%1.svg".arg(model.color));
                        sourceSize.width: width > height ? height : width;
                        sourceSize.height: width > height ? height : width;
                        Label {
                            anchors.centerIn: parent;
                            width: parent.width;
                            horizontalAlignment: Text.AlignHCenter;
                            text: model.colorCount;
                            color: "white";
                            font.bold: true;
                        }
                        Label {
                            anchors {
                                left: parent.right;
                                leftMargin: Constants.DefaultMargin;
                                verticalCenter: parent.verticalCenter;
                            }
                            color: Kirigami.Theme.highlightColor;
                            opacity: 0.6;
                            text: model.categoryName;
                        }
                    }
                    MouseArea {
                        anchors {
                            top: parent.top;
                            left: parent.left;
                            right: parent.right;
                            verticalCenter: colorImg.verticalCenter;
                        }
                        height: colorImg.height;
                        onClicked: base.canvas.notes.toggleExpanded(index);
                    }
                    Label {
                        anchors {
                            left: parent.left;
                            right: parent.right;
                            bottom: parent.bottom;
                            margins: Constants.DefaultMargin;
                        }
                        height: font.pixelSize + Constants.DefaultMargin * 2;
                        text: model.text;
                        color: "#5b6573";
                        opacity: model.expanded ? 1 : 0;
                        Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
                    }
                    Image {
                        anchors {
                            left: parent.left;
                            bottom: parent.bottom;
                            margins: Constants.DefaultMargin;
                        }
                        height: Constants.GridHeight - Constants.DefaultMargin;
                        width: height;
                        opacity: model.expanded ? 1 : 0;
                        Behavior on opacity { PropertyAnimation { duration: Constants.AnimationDuration; } }
                        source: model.image;
                        Label {
                            anchors {
                                left: parent.right;
                                margins: Constants.DefaultMargin;
                                verticalCenter: parent.verticalCenter;
                            }
                            visible: parent.source != "";
                            color: "#5b6573";
                            text: "Stamp note";
                        }
                    }
                }
            }
        }
    }
    Item {
        id: finalNote;
        anchors {
            left: parent.left;
            right: parent.right;
            bottom: parent.bottom;
        }
        height: Constants.GridHeight;
        Rectangle {
            anchors.fill: parent;
            color: Kirigami.Theme.backgroundColor;
            opacity: 0.7;
        }
        Rectangle {
            anchors {
                fill: parent;
                margins: Constants.DefaultMargin;
            }
            color: "white";
            MouseArea {
                anchors.fill: parent;
                onClicked: {
                    viewLoader.item.scrollToEnd();
                    notesPageStack.customNoteTitleText = "ADD FINAL NOTE";
                    notesPageStack.push(customNoteView);
                }
            }
            Row {
                anchors.centerIn: parent;
                height: parent.height / 3;
                spacing: Constants.DefaultMargin;
                Kirigami.Icon {
                    height: parent.height;
                    width: height;
                    source: "comment-new";


                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter;
                    width: paintedWidth;
                    font.pixelSize: parent.height;
                    color: Kirigami.Theme.highlightColor;
                    text: "Add Final Note";
                    opacity: 0.6;
                }
            }
        }
    }
}
