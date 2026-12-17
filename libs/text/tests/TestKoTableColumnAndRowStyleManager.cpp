/*
 *  This file is part of Calligra tests
 *
 *  SPDX-FileCopyrightText: 2009-2010 C. Boemann <cbo@kogmbh.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "TestKoTableColumnAndRowStyleManager.h"

#include "../KoTableColumnAndRowStyleManager.h"
#include "styles/KoTableCellStyle.h"
#include "styles/KoTableColumnStyle.h"
#include "styles/KoTableRowStyle.h"
#include "styles/KoTableStyle.h"

#include <QTest>
#include <QTextBlock>
#include <QTextTable>

void TestKoTableColumnAndRowStyleManager::testColumns()
{
    KoTableColumnAndRowStyleManager manager;

    KoTableColumnStyle style1;
    KoTableColumnStyle style2;
    KoTableColumnStyle style3;

    manager.setColumnStyle(0, style1);
    manager.setColumnStyle(2, style2);

    QVERIFY(manager.columnStyle(0) == style1);
    // column 1 is a default inited style
    QVERIFY(manager.columnStyle(2) == style2);

    manager.insertColumns(1, 2, style3);

    QVERIFY(manager.columnStyle(0) == style1);
    QVERIFY(manager.columnStyle(1) == style3);
    QVERIFY(manager.columnStyle(2) == style3);
    // column 3 is a default inited style
    QVERIFY(manager.columnStyle(4) == style2);

    manager.removeColumns(2, 2);

    QVERIFY(manager.columnStyle(0) == style1);
    QVERIFY(manager.columnStyle(1) == style3);
    QVERIFY(manager.columnStyle(2) == style2);
}

void TestKoTableColumnAndRowStyleManager::testRows()
{
    KoTableColumnAndRowStyleManager manager;

    KoTableRowStyle style1;
    KoTableRowStyle style2;
    KoTableRowStyle style3;

    manager.setRowStyle(0, style1);
    manager.setRowStyle(2, style2);

    QVERIFY(manager.rowStyle(0) == style1);
    QVERIFY(manager.rowStyle(2) == style2);

    manager.insertRows(1, 2, style3);

    QVERIFY(manager.rowStyle(0) == style1);
    QVERIFY(manager.rowStyle(1) == style3);
    QVERIFY(manager.rowStyle(2) == style3);
    // row 3 is a default inited style
    QVERIFY(manager.rowStyle(4) == style2);

    manager.removeRows(2, 2);

    QVERIFY(manager.rowStyle(0) == style1);
    QVERIFY(manager.rowStyle(1) == style3);
    QVERIFY(manager.rowStyle(2) == style2);
}

void TestKoTableColumnAndRowStyleManager::testRestoreCoveredCells()
{
    using Manager = KoTableColumnAndRowStyleManager;
    QTextDocument document;
    QTextCursor cursor(&document);
    auto *table = cursor.insertTable(1, 3);
    table->mergeCells(0, 0, 1, 3);

    QTextDocument recovered;
    recovered.setPlainText(QStringLiteral("First paragraph\nSecond paragraph"));
    auto content = QSharedPointer<Manager::CoveredCell::Content>::create();
    content->fragment = QTextDocumentFragment(&recovered);
    content->firstBlock = recovered.firstBlock().blockFormat();
    content->firstBlockCharacters = recovered.firstBlock().charFormat();
    Manager::CoveredCell textPayload;
    textPayload.content = content;
    const QVariantMap values{{QStringLiteral("office:value"), QStringLiteral("12")}};
    textPayload.format.setProperty(KoTableCellStyle::OdfCellValues, values);
    Manager::CoveredCell unsupportedPayload;
    unsupportedPayload.xml = "<table:covered-table-cell/>";
    const Manager::CoveredCells covered{{{0, 1}, textPayload}, {{0, 2}, unsupportedPayload}};
    auto format = table->format();
    format.setProperty(KoTableStyle::CoveredCellData, QVariant::fromValue(covered));
    table->setFormat(format);

    cursor.beginEditBlock();
    table->splitCell(0, 0, 1, 1);
    Manager::restoreCoveredCells(table, QRect(0, 0, 3, 1));
    cursor.endEditBlock();

    const auto restored = table->cellAt(0, 1);
    const auto first = restored.firstCursorPosition().block();
    QCOMPARE(first.text(), QStringLiteral("First paragraph"));
    QCOMPARE(first.next().text(), QStringLiteral("Second paragraph"));
    QCOMPARE(restored.format().property(KoTableCellStyle::OdfCellValues).toMap(), values);
    const auto remaining = table->format().property(KoTableStyle::CoveredCellData).value<Manager::CoveredCells>();
    QCOMPARE(remaining.size(), 1);
    QCOMPARE(remaining.value({0, 2}).xml, unsupportedPayload.xml);

    document.undo();
    QCOMPARE(table->cellAt(0, 0).columnSpan(), 3);
    QCOMPARE(table->format().property(KoTableStyle::CoveredCellData).value<Manager::CoveredCells>().size(), 2);

    document.redo();
    QCOMPARE(table->cellAt(0, 0).columnSpan(), 1);
    QCOMPARE(table->cellAt(0, 1).firstCursorPosition().block().text(), QStringLiteral("First paragraph"));
}

QTEST_MAIN(TestKoTableColumnAndRowStyleManager)
