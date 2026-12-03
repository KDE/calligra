/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.calligra.gemini
import org.kde.ki18n

Kirigami.ScrollablePage {
    id: root

    /// Emitted with a newfile:// url describing the document
    signal createRequested(url: string)

    readonly property bool customSize: paperSizeList.currentIndex === 0

    function createDocument(): void {
        const paperSize = paperSizeModel.get(paperSizeList.currentIndex);
        const width = root.customSize ? widthInput.realValue : paperSize.width;
        const height = root.customSize ? heightInput.realValue : paperSize.height;
        // The page layout values are in millimeters, whatever the unit
        const query = [
            "mimetype=" + ApplicationController.wordsMimeType,
            "columncount=" + columnCount.value,
            "columngap=" + columnSpacing.realValue,
            "unit=" + unitList.currentValue,
            "pageformat=" + paperSize.name,
            "pageorientation=" + (portraitButton.checked ? 0 : 1),
            "height=" + height,
            "width=" + width,
            "topmargin=" + marginTop.realValue,
            "leftmargin=" + marginLeft.realValue,
            "rightmargin=" + marginRight.realValue,
            "bottommargin=" + marginBottom.realValue,
            "facingpages=" + (facingButton.checked ? 1 : 0),
        ];
        root.createRequested("newfile:///?" + query.join("&"));
    }

    title: KI18n.i18nc("@title", "Create Custom Document")

    actions: Kirigami.Action {
        text: KI18n.i18nc("@action:button", "Create Document")
        icon.name: "document-new"
        onTriggered: root.createDocument()
    }

    ListModel {
        id: paperSizeModel

        Component.onCompleted: {
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "Custom"), name: "Custom", width: 210.0, height: 297.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "Screen"), name: "Screen", width: 210.0, height: 297.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A0"), name: "A0", width: 841.0, height: 1189.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A1"), name: "A1", width: 594.0, height: 841.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A2"), name: "A2", width: 420.0, height: 594.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A3"), name: "A3", width: 297.0, height: 420.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A4"), name: "A4", width: 210.0, height: 297.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A5"), name: "A5", width: 148.0, height: 210.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A6"), name: "A6", width: 105.0, height: 148.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A7"), name: "A7", width: 74.0, height: 105.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A8"), name: "A8", width: 52.0, height: 74.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO A9"), name: "A9", width: 37.0, height: 52.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B0"), name: "B0", width: 1030.0, height: 1456.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B1"), name: "B1", width: 728.0, height: 1030.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B2"), name: "B2", width: 515.0, height: 728.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B3"), name: "B3", width: 364.0, height: 515.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B4"), name: "B4", width: 257.0, height: 364.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B5"), name: "B5", width: 182.0, height: 257.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B6"), name: "B6", width: 128.0, height: 182.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO B10"), name: "B10", width: 32.0, height: 45.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO C5"), name: "C5", width: 163.0, height: 229.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "ISO DL"), name: "DL", width: 110.0, height: 220.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Letter"), name: "Letter", width: 215.9, height: 279.4 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Legal"), name: "Legal", width: 215.9, height: 355.6 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Executive"), name: "Executive", width: 191.0, height: 254.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Folio"), name: "Folio", width: 210.0, height: 330.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Ledger"), name: "Ledger", width: 432.0, height: 279.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Tabloid"), name: "Tabloid", width: 279.0, height: 432.0 });
            append({ text: KI18n.i18nc("@item:inlistbox paper size", "US Common 10"), name: "Comm10", width: 105.0, height: 241.0 });
            paperSizeList.currentIndex = 6;
        }
    }

    component MillimeterField: QQC2.SpinBox {
        id: field

        property real realValue: value / 100

        from: 0
        to: 999999
        stepSize: 100
        editable: true
        textFromValue: (value, locale) => KI18n.i18nc("@label:spinbox value in millimeters", "%1 mm", Number(value / 100).toLocaleString(locale, "f", 2))
        valueFromText: (text, locale) => Math.round(Number.fromLocaleString(locale, text.replace(/[^0-9.,-]/g, "")) * 100)
        // The text has a unit suffix, valueFromText strips it
        validator: RegularExpressionValidator {
            regularExpression: /.*/
        }
    }

    Kirigami.FormLayout {
        QQC2.ComboBox {
            id: unitList

            Kirigami.FormData.label: KI18n.i18nc("@label:listbox", "Unit:")
            textRole: "text"
            valueRole: "unit"
            model: [
                { text: KI18n.i18nc("@item:inlistbox", "Millimeters (mm)"), unit: "mm" },
                { text: KI18n.i18nc("@item:inlistbox", "Centimeters (cm)"), unit: "cm" },
                { text: KI18n.i18nc("@item:inlistbox", "Decimeters (dm)"), unit: "dm" },
                { text: KI18n.i18nc("@item:inlistbox", "Inches (in)"), unit: "in" },
                { text: KI18n.i18nc("@item:inlistbox", "Pica (pi)"), unit: "pi" },
                { text: KI18n.i18nc("@item:inlistbox", "Cicero (cc)"), unit: "cc" },
                { text: KI18n.i18nc("@item:inlistbox", "Points (pt)"), unit: "pt" },
            ]
            currentIndex: 6
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: KI18n.i18nc("@title:group", "Page")
        }

        QQC2.ComboBox {
            id: paperSizeList

            Kirigami.FormData.label: KI18n.i18nc("@label:listbox", "Size:")
            textRole: "text"
            model: paperSizeModel
        }
        MillimeterField {
            id: widthInput

            Kirigami.FormData.label: KI18n.i18nc("@label:spinbox", "Width:")
            visible: root.customSize
            from: 100
            value: 21000
        }
        MillimeterField {
            id: heightInput

            Kirigami.FormData.label: KI18n.i18nc("@label:spinbox", "Height:")
            visible: root.customSize
            from: 100
            value: 29700
        }
        RowLayout {
            Kirigami.FormData.label: KI18n.i18nc("@label", "Orientation:")

            QQC2.RadioButton {
                id: portraitButton
                text: KI18n.i18nc("@option:radio page orientation", "Portrait")
                checked: true
            }
            QQC2.RadioButton {
                text: KI18n.i18nc("@option:radio page orientation", "Landscape")
            }
        }
        RowLayout {
            Kirigami.FormData.label: KI18n.i18nc("@label", "Pages:")

            QQC2.RadioButton {
                text: KI18n.i18nc("@option:radio", "Single sided")
                checked: true
            }
            QQC2.RadioButton {
                id: facingButton
                text: KI18n.i18nc("@option:radio", "Facing")
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: KI18n.i18nc("@title:group", "Columns")
        }

        QQC2.SpinBox {
            id: columnCount

            Kirigami.FormData.label: KI18n.i18nc("@label:spinbox", "Number of columns:")
            from: 1
            to: 6
            value: 1
        }
        MillimeterField {
            id: columnSpacing

            Kirigami.FormData.label: KI18n.i18nc("@label:spinbox", "Spacing:")
            enabled: columnCount.value > 1
            value: 2000
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: KI18n.i18nc("@title:group", "Margins")
        }

        MillimeterField {
            id: marginTop

            Kirigami.FormData.label: KI18n.i18nc("@label:spinbox", "Top:")
            value: 2000
        }
        MillimeterField {
            id: marginBottom

            Kirigami.FormData.label: KI18n.i18nc("@label:spinbox", "Bottom:")
            value: 2000
        }
        MillimeterField {
            id: marginLeft

            Kirigami.FormData.label: facingButton.checked ? KI18n.i18nc("@label:spinbox page margin", "Binding:") : KI18n.i18nc("@label:spinbox", "Left:")
            value: 2000
        }
        MillimeterField {
            id: marginRight

            Kirigami.FormData.label: facingButton.checked ? KI18n.i18nc("@label:spinbox page margin", "Outside:") : KI18n.i18nc("@label:spinbox", "Right:")
            value: 2000
        }
    }
}
