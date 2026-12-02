/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami 2.7 as Kirigami
import org.kde.kirigamiaddons.delegates as Delegates
import "components"
import org.kde.calligra.gemini
import org.kde.calligra 1.0 as Calligra

Rectangle {
    id: base;
    color: Kirigami.Theme.backgroundColor;
    property int currentSlide: 0;
    property int timePassed: 0;
    Connections {
        target: pageStack.layers;
        onCurrentPageChanged: timePassed = 0;
    }
    function changeSlide(goToSlide) {
        fakePieChart.opacity = 0;
        fakePieChartTapped.opacity = 0;
        laserScribbler.opacity = 1;
        laserScribbler.clear();
        scribbler.opacity = 0;
        scribbler.clear();
        base.currentSlide = goToSlide;
    }

    // Show the slides full screen on an external screen, if there is one
    Window {
        id: presentationWindow;
        readonly property var targetScreen: Qt.application.screens.length > 1 ? Qt.application.screens[Qt.application.screens.length - 1] : null;
        title: i18nc("@title:window", "Presentation");
        color: "black";
        screen: targetScreen;
        x: targetScreen ? targetScreen.virtualX : 0;
        y: targetScreen ? targetScreen.virtualY : 0;
        visibility: targetScreen ? Window.FullScreen : Window.Hidden;

        Calligra.ContentsModel {
            id: presentationScreenModel;
            document: presentationModel.document;
            thumbnailSize: Qt.size(presentationWindow.width, presentationWindow.height);
        }
        Calligra.ImageDataItem {
            anchors.fill: parent;
            data: presentationScreenModel.thumbnail(base.currentSlide, presentationWindow.width);
        }
    }
    Item {
        id: currentSlideContainer;
        anchors {
            fill: parent;
            topMargin: Kirigami.Units.gridUnit * 5.25;
            leftMargin: 10;
            rightMargin: parent.width / 3;
            bottomMargin: Kirigami.Units.gridUnit * 6.25;
        }
        Rectangle {
            anchors.fill: parent;
            opacity: 0.6;
        }
        Calligra.ImageDataItem {
//             id: thumbnail;
            anchors.fill: parent;
//             anchors.horizontalCenter: parent.horizontalCenter;

//             width: parent.ListView.view.thumbnailWidth;
//             height: parent.ListView.view.thumbnailHeight;

            data: presentationModel.thumbnail(currentSlide, width);
            visible: fakePieChart.opacity === 0 && fakePieChartTapped.opacity === 0;
        }
//         Thumbnail {
//             anchors.fill: parent;
//             content: presentationModel.thumbnail(currentSlide);
//         }
        Image {
            id: fakePieChart;
            opacity: 0;
            Behavior on opacity { NumberAnimation { duration: Kirigami.Units.shortDuration; } }
            anchors.fill: parent;
            fillMode: Image.PreserveAspectFit
            source: Qt.resolvedUrl("assets/intel-Stage-Slide-PieChart-Default.svg");
            MouseArea {
                anchors.fill: parent;
                enabled: parent.opacity > 0;
                onClicked: fakePieChartTapped.opacity = 1;
            }
        }
        Image {
            id: fakePieChartTapped;
            opacity: 0;
            Behavior on opacity { NumberAnimation { duration: Kirigami.Units.shortDuration; } }
            anchors.fill: parent;
            fillMode: Image.PreserveAspectFit
            source: Qt.resolvedUrl("assets/intel-Stage-Slide-PieChart-PieceTappedOn.svg");
            MouseArea {
                anchors.fill: parent;
                enabled: parent.opacity > 0;
                onClicked: fakePieChartTapped.opacity = 0;
            }
        }
        ScribbleArea {
            id: laserScribbler;
            anchors.fill: parent;
            opacity: 1;
            color: "#ff0000";
            penWidth: 10;
            Behavior on opacity { NumberAnimation { duration: Kirigami.Units.shortDuration; } }
            onPaintingStarted: laserTimer2.stop();
            onPaintingStopped: laserTimer2.start();
            Timer {
                id: laserTimer;
                repeat: false; interval: Kirigami.Units.shortDuration;
                onTriggered: laserScribbler.clear();
            }
            Timer {
                id: laserTimer2;
                repeat: false; interval: 1000;
                onTriggered: laserScribbler.clear();
            }
        }
        ScribbleArea {
            id: scribbler;
            anchors.fill: parent;
            opacity: 0;
            color: "#dff03c";
            penWidth: 40;
            Behavior on opacity { NumberAnimation { duration: Kirigami.Units.shortDuration; } }
            Timer {
                id: scribbleTimer;
                repeat: false; interval: Kirigami.Units.shortDuration;
                onTriggered: scribbler.clear();
            }
        }
    }
    Item {
        id: nextSlideContainer;
        anchors {
            top: parent.top;
            topMargin: Kirigami.Units.gridUnit * 5.25;
            left: currentSlideContainer.right;
            leftMargin: 10;
            right: parent.right;
            rightMargin: 10;
        }
        height: width * (currentSlideContainer.height / currentSlideContainer.width);
        Rectangle {
            anchors.fill: parent;
            opacity: 0.6;
        }
        Calligra.ImageDataItem {
//             id: thumbnail;
            anchors.fill: parent;
//             anchors.horizontalCenter: parent.horizontalCenter;

//             width: parent.ListView.view.thumbnailWidth;
//             height: parent.ListView.view.thumbnailHeight;

            data: presentationModel.thumbnail(currentSlide + 1, width);
//             visible: fakePieChart.opacity === 0 && fakePieChartTapped.opacity === 0;
        }
//         Thumbnail {
//             anchors.fill: parent;
//             content: presentationModel.thumbnail(currentSlide + 1);
//         }
        MouseArea {
            anchors.fill: parent;
            onClicked: {
                if(base.currentSlide < presentationModel.canvas.slideCount()) {
                    base.changeSlide(base.currentSlide + 1);
                }
            }
        }
    }
    Kirigami.Icon {
        anchors {
            top: parent.top;
            right: parent.right;
            rightMargin: 20;
        }
        height: Kirigami.Units.gridUnit * 5.25;
        width: Kirigami.Units.gridUnit * 4.25;
        source: "application-exit";

        MouseArea {
            anchors.fill: parent;
            onClicked: {
                if(applicationWindow().visibility === Window.FullScreen) {
                    applicationWindow().showMaximized();
                }
                pageStack.layers.pop();
            }
        }
    }
    Label {
        anchors {
            top: parent.top;
            left: parent.left;
            right: parent.right;
        }
        horizontalAlignment: Text.AlignHCenter;
        verticalAlignment: Text.AlignVCenter;
        height: Kirigami.Units.gridUnit * 5.25
        font: Kirigami.Theme.defaultFont;
        color: Kirigami.Theme.textColor;
        Timer {
            interval: 1000;
            running: true;
            repeat: true;
            triggeredOnStart: true;
            function offset() {return new Date().getTimezoneOffset()*60000}
            onTriggered: {
                base.timePassed = base.timePassed + 1000;
                parent.text = Qt.formatTime(new Date(base.timePassed + offset()), "hh:mm:ss");
            }
        }
    }
    Row {
        anchors {
            left: parent.left;
            bottom: parent.bottom;
            margins: Kirigami.Units.largeSpacing;
        }
        height: Kirigami.Units.gridUnit * 4.25;
        spacing: Kirigami.Units.largeSpacing;
        QQC2.Button {
            height: parent.height;
            width: height;
            icon.name: "notifications";
            checked: fakePieChart.opacity === 1 || fakePieChartTapped.opacity === 1;
            onClicked: {
                if(fakePieChart.opacity === 0) {
                    fakePieChart.opacity = 1;
                    laserScribbler.opacity = 0;
                    scribbler.opacity = 0;
                    scribbleTimer.start();
                }
                else {
                    fakePieChart.opacity = 0;
                    fakePieChartTapped.opacity = 0;
                }
            }
        }
        QQC2.Button {
            height: parent.height;
            width: height;
            icon.name: "cursor-arrow";
            checked: laserScribbler.opacity === 1;
            onClicked: {
                if(laserScribbler.opacity === 0) {
                    fakePieChart.opacity = 0;
                    fakePieChartTapped.opacity = 0;
                    laserScribbler.opacity = 1;
                    scribbler.opacity = 0;
                    scribbleTimer.start();
                }
                else {
                    laserScribbler.opacity = 0;
                }
            }
        }
        QQC2.Button {
            height: parent.height;
            width: height;
            icon.name: "draw-highlight";
            checked: scribbler.opacity === 0.7;
            onClicked: {
                if(scribbler.opacity === 0) {
                    fakePieChart.opacity = 0;
                    fakePieChartTapped.opacity = 0;
                    laserScribbler.opacity = 0;
                    scribbler.opacity = 0.7;
                    scribbleTimer.stop();
                }
                else {
                    scribbler.opacity = 0;
                    scribbleTimer.start();
                }
            }
        }
    }
    Row {
        anchors {
            horizontalCenter: parent.horizontalCenter;
            bottom: parent.bottom;
            margins: Kirigami.Units.largeSpacing;
        }
        height: Kirigami.Units.gridUnit * 4.25;
        spacing: Kirigami.Units.largeSpacing;
        QQC2.Button {
            height: parent.height;
            width: height;
            icon.name: "go-previous";
            onClicked: {
                if(base.currentSlide > 0) {
                    base.changeSlide(base.currentSlide - 1);
                }
            }
        }
        QQC2.Button {
            height: parent.height;
            width: height;
            icon.name: "go-next";
            onClicked: {
                if(base.currentSlide < presentationModel.canvas.slideCount()) {
                    base.changeSlide(base.currentSlide + 1);
                }
            }
        }
    }
    QQC2.Button {
        anchors {
            right: parent.right;
            bottom: parent.bottom;
            margins: Kirigami.Units.largeSpacing;
        }
        height: Kirigami.Units.gridUnit * 4.25;
        width: height;
        icon.name: "view-presentation";
        onClicked: base.state = "sidebarShown";
    }
    states: State {
        name: "sidebarShown"
        AnchorChanges { target: fxSidebar; anchors.left: undefined; anchors.right: parent.right; }
    }
    transitions: Transition {
        AnchorAnimation { duration: Kirigami.Units.shortDuration; easing.type: Easing.InOutQuad; }
    }
    Item {
        id: fxSidebar;
        anchors {
            top: parent.top;
            left: parent.right;
            bottom: parent.bottom;
        }
        Rectangle {
            anchors.fill: parent;
            color: Kirigami.Theme.backgroundColor
        }
        Rectangle {
            anchors {
                top: parent.top;
                left: parent.left;
                right: parent.right;
            }
            height: Constants.GridHeight;
            color: Kirigami.Theme.alternateBackgroundColor
            QQC2.Label {
                anchors.fill: parent;
                horizontalAlignment: Text.AlignHCenter;
                verticalAlignment: Text.AlignVCenter;
                text: i18nc("@title:group", "Transition Effects")
            }
            Rectangle {
                anchors {
                    left: parent.left;
                    right: parent.right;
                    bottom: parent.bottom;
                }
                height: 1;
                color: Kirigami.Theme.disabledTextColor;
            }
            MouseArea {
                anchors.fill: parent;
                onClicked: base.state = "";
            }
        }
        width: Constants.GridWidth * 2;
        Rectangle {
            anchors {
                top: parent.top;
                left: parent.left;
                bottom: parent.bottom;
            }
            width: 1;
            color: "white";
        }
        ListView {
            anchors {
                fill: parent;
                topMargin: Constants.GridHeight;
                leftMargin: 1;
            }
            clip: true;
            model: ListModel {
                ListElement { text: "Fade"; }
                ListElement { text: "Dissolve"; }
                ListElement { text: "Slide in"; }
                ListElement { text: "Bounce"; }
                ListElement { text: "Fan"; }
                ListElement { text: "Snake"; }
                ListElement { text: "Spiral"; }
                ListElement { text: "Swap effect"; }
            }
            delegate: Delegates.RoundedItemDelegate {
                height: Constants.GridHeight * 2;
                width: ListView.view.width;

                highlighted: false
                Accessible.name: model.text
                onClicked: {
                    base.state = ""
                    if (base.currentSlide < presentationModel.canvas.slideCount())
                        base.changeSlide(base.currentSlide + 1)
                }
                contentItem: Item {
                    Kirigami.Icon {
                        anchors.centerIn: parent;
                        height: Constants.GridHeight * 1.3;
                        width: height;
                        source: "view-presentation";


                    }
                    QQC2.Label {
                        anchors {
                            left: parent.left;
                            right: parent.right;
                            bottom: parent.bottom;
                            margins: Kirigami.Units.largeSpacing;
                        }
                        height: font.pixelSize;
                        horizontalAlignment: Text.AlignHCenter;
                        verticalAlignment: Text.AlignVCenter;
                        text: model.text;
                    }
                    Rectangle {
                        anchors {
                            left: parent.left;
                            right: parent.right;
                            bottom: parent.bottom;
                        }
                        height: 1;
                        color: Kirigami.Theme.disabledTextColor;
                    }
                }
            }
        }
    }
}
