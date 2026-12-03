/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.calligra as Calligra
import org.kde.ki18n

// Presenter console, with the slides shown full screen on an external screen if there is one
Kirigami.Page {
    id: root

    required property Calligra.ContentsModel contentsModel

    property int currentSlide: 0
    property int elapsedSeconds: 0
    readonly property int slideCount: contentsModel.document ? contentsModel.document.indexCount : 0

    signal closeRequested()

    function goToSlide(slide: int): void {
        if (slide < 0 || slide >= slideCount) {
            return;
        }
        laserScribbler.clear();
        highlighter.clear();
        currentSlide = slide;
    }

    function formatDuration(seconds: int): string {
        const pad = value => String(value).padStart(2, '0');
        return pad(Math.floor(seconds / 3600)) + ":" + pad(Math.floor(seconds / 60) % 60) + ":" + pad(seconds % 60);
    }

    component Slide: Item {
        id: slide

        property int index
        readonly property alias imageItem: image

        Calligra.ImageDataItem {
            id: image
            readonly property real aspectRatio: image.implicitHeight > 0 ? image.implicitWidth / image.implicitHeight : 4 / 3
            anchors.centerIn: parent
            width: Math.min(slide.width, slide.height * image.aspectRatio)
            height: image.width / image.aspectRatio
            data: root.contentsModel.thumbnail(slide.index, slide.width)
        }
    }

    title: KI18n.i18nc("@title", "Slide %1 of %2", root.currentSlide + 1, root.slideCount)

    actions: [
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Previous Slide")
            icon.name: "go-previous"
            enabled: root.currentSlide > 0
            displayHint: Kirigami.DisplayHint.IconOnly
            onTriggered: root.goToSlide(root.currentSlide - 1)
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "Next Slide")
            icon.name: "go-next"
            enabled: root.currentSlide < root.slideCount - 1
            displayHint: Kirigami.DisplayHint.IconOnly
            onTriggered: root.goToSlide(root.currentSlide + 1)
        },
        Kirigami.Action {
            separator: true
        },
        Kirigami.Action {
            id: pointerAction
            text: KI18n.i18nc("@action:intoolbar", "Pointer")
            icon.name: "cursor-arrow"
            checkable: true
            checked: true
            QQC2.ActionGroup.group: toolGroup
        },
        Kirigami.Action {
            id: highlighterAction
            text: KI18n.i18nc("@action:intoolbar", "Highlighter")
            icon.name: "draw-highlight"
            checkable: true
            QQC2.ActionGroup.group: toolGroup
        },
        Kirigami.Action {
            separator: true
        },
        Kirigami.Action {
            text: KI18n.i18nc("@action:intoolbar", "End Presentation")
            icon.name: "media-playback-stop"
            shortcut: "Escape"
            onTriggered: root.closeRequested()
        }
    ]

    QQC2.ActionGroup {
        id: toolGroup
    }

    Shortcut {
        sequences: ["Right", "Down", "PgDown", "Space"]
        onActivated: root.goToSlide(root.currentSlide + 1)
    }
    Shortcut {
        sequences: ["Left", "Up", "PgUp", "Backspace"]
        onActivated: root.goToSlide(root.currentSlide - 1)
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: root.elapsedSeconds++
    }

    RowLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.largeSpacing

        Slide {
            id: currentSlideView
            index: root.currentSlide
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 2

            ScribbleArea {
                id: laserScribbler
                anchors.fill: currentSlideView.imageItem
                visible: pointerAction.checked
                color: "#ff0000"
                penWidth: 10
                onPaintingStarted: laserTimer.stop()
                onPaintingStopped: laserTimer.start()

                Timer {
                    id: laserTimer
                    interval: 1000
                    onTriggered: laserScribbler.clear()
                }
            }
            ScribbleArea {
                id: highlighter
                anchors.fill: currentSlideView.imageItem
                visible: highlighterAction.checked
                opacity: 0.7
                color: "#dff03c"
                penWidth: 40
                onVisibleChanged: clear()
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Heading {
                text: KI18n.i18nc("@title:group", "Next Slide")
                level: 3
            }
            Slide {
                index: root.currentSlide + 1
                visible: root.currentSlide < root.slideCount - 1
                Layout.fillWidth: true
                Layout.preferredHeight: width * currentSlideView.imageItem.height / Math.max(1, currentSlideView.imageItem.width)

                TapHandler {
                    onTapped: root.goToSlide(root.currentSlide + 1)
                }
            }
            QQC2.Label {
                text: KI18n.i18nc("@info", "End of the presentation")
                visible: root.currentSlide >= root.slideCount - 1
                color: Kirigami.Theme.disabledTextColor
            }
            Item {
                Layout.fillHeight: true
            }
            Kirigami.Heading {
                text: root.formatDuration(root.elapsedSeconds)
                level: 1
                font.features: ({ "tnum": 1 })
                Layout.alignment: Qt.AlignHCenter

                TapHandler {
                    onTapped: root.elapsedSeconds = 0
                }
                QQC2.ToolTip.text: KI18n.i18nc("@info:tooltip", "Time elapsed. Click to reset.")
                QQC2.ToolTip.visible: hoverHandler.hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                HoverHandler {
                    id: hoverHandler
                }
            }
        }
    }

    Window {
        id: presentationWindow

        readonly property var targetScreen: Application.screens.length > 1 ? Application.screens[Application.screens.length - 1] : null

        title: KI18n.i18nc("@title:window", "Presentation")
        color: "black"
        screen: targetScreen
        x: targetScreen ? targetScreen.virtualX : 0
        y: targetScreen ? targetScreen.virtualY : 0
        visibility: targetScreen ? Window.FullScreen : Window.Hidden

        Slide {
            anchors.fill: parent
            index: root.currentSlide
        }
    }
}
