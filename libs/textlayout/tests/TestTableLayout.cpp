/*
 *  This file is part of Calligra tests
 *
 *  SPDX-FileCopyrightText: 2006-2010 Thomas Zander <zander@kde.org>
 *  SPDX-FileCopyrightText: 2011 C. Boemann <cbo@boemann.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "TestTableLayout.h"
#include "MockRootAreaProvider.h"

#include <FrameIterator.h>
#include <KoCharAreaInfo.h>
#include <KoInlineTextObjectManager.h>
#include <KoListLevelProperties.h>
#include <KoListStyle.h>
#include <KoParagraphStyle.h>
#include <KoPointedAt.h>
#include <KoStyleManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoTextBlockBorderData.h>
#include <KoTextBlockData.h>
#include <KoTextDebug.h>
#include <KoTextDocument.h>
#include <KoTextPage.h>
#include <KoTextTableTemplate.h>
#include <TableIterator.h>

#include <KoPostscriptPaintDevice.h>

#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QRegularExpression>
#include <QTest>
#include <QTextCursor>
#include <QTextTable>

#include <TextLayoutDebug.h>

#define FRAME_SPACING 10.0

// NOTE: The first area seems to layout a line (or block) even when none has been added,
// which means it must be taken into consideration when using hitTest() to find a table.
// TODO: The offset needed are based on guesswork and experiments, so needs investigation.
#define TABLE_OFFSET 10.
#define BLOCK_HEIGHT 13.2
#define TABLE_OFFSET_FIRST_AREA BLOCK_HEIGHT + 6

using namespace Qt::StringLiterals;

// Scales heights tuned for a 13.92pt line to the line height of the test font.
static qreal scaled(qreal height)
{
    KoPostscriptPaintDevice device;
    QFont font(u"Sans Serif"_s);
    font.setPointSizeF(12.0);
    return height * QFontMetricsF(QFont(font, &device)).height() / 13.92;
}

namespace
{
struct Token {
    QString text;
    QRectF rect;
};

// Words such as "R12" in each area, in the order the area reports them.
QList<QList<Token>> areaTokens(const MockRootAreaProvider *provider)
{
    static const QRegularExpression word(QStringLiteral("[A-Z]\\d+"));
    QList<QList<Token>> areas;
    for (const auto *area : provider->m_areas) {
        const auto infos = area->generateCharAreaInfos();
        QString text;
        for (const auto &info : infos) {
            text.append(info.character.isLetterOrNumber() ? info.character : QLatin1Char(' '));
        }
        QList<Token> tokens;
        for (const auto &match : word.globalMatch(text)) {
            tokens.append({match.captured(), infos[match.capturedStart()].rect.united(infos[match.capturedEnd() - 1].rect)});
        }
        areas.append(tokens);
    }
    return areas;
}

QStringList texts(const QList<Token> &tokens)
{
    QStringList result;
    for (const auto &token : tokens) {
        result.append(token.text);
    }
    return result;
}

int rowOf(const Token &token)
{
    return token.text.mid(1).toInt();
}
}

void TestTableLayout::initTestCase()
{
    m_doc = nullptr;
    m_layout = nullptr;
    m_provider = nullptr;
    m_styleManager = nullptr;

    m_loremIpsum = QString(
        "Lorem ipsum dolor sit amet, XgXgectetuer adiXiscing elit, sed diam nonummy nibh euismod tincidunt ut laoreet dolore magna aliquam erat volutpat. Ut "
        "wisi enim ad minim veniam, quis nostrud exerci tation ullamcorper suscipit lobortis nisl ut aliquip ex ea commodo consequat. Duis autem vel eum "
        "iriure dolor in hendrerit in vulputate velit esse molestie consequat, vel illum dolore eu feugiat nulla facilisis at vero eros et accumsan et iusto "
        "odio dignissim qui blandit praesent luptatum zzril delenit augue duis dolore te feugait nulla facilisi.");
}

void TestTableLayout::cleanupTestCase()
{
    delete m_doc;
    m_doc = nullptr;
    m_layout = nullptr;
    delete m_provider;
    m_provider = nullptr;
    m_styleManager = nullptr;
}

QTextCursor TestTableLayout::setupTest()
{
    delete m_doc;
    m_layout = nullptr;
    delete m_provider;
    m_styleManager = nullptr;

    m_doc = new QTextDocument;
    Q_ASSERT(m_doc);

    m_provider = new MockRootAreaProvider();
    Q_ASSERT(m_provider);
    KoTextDocument(m_doc).setInlineTextObjectManager(new KoInlineTextObjectManager(m_doc));

    m_doc->setDefaultFont(QFont("Sans Serif", 12, QFont::Normal, false)); // do it manually since we do not load the appDefaultStyle

    m_styleManager = new KoStyleManager(m_doc);
    KoTextDocument(m_doc).setStyleManager(m_styleManager);

    m_layout = new KoTextDocumentLayout(m_doc, m_provider);
    Q_ASSERT(m_layout);
    m_doc->setDocumentLayout(m_layout);

    m_block = m_doc->begin();
    QTextCursor cursor(m_doc);

    return cursor;
}

void TestTableLayout::setupTest(const QString &mergedText,
                                const QString &topRightText,
                                const QString &midRightText,
                                const QString &bottomLeftText,
                                const QString &bottomMidText,
                                const QString &bottomRightText,
                                KoTableStyle *tableStyle)
{
    QTextCursor cursor = setupTest();

    KoParagraphStyle style;
    style.setStyleId(101); // needed to do manually since we don't use the stylemanager
    style.applyStyle(m_block);
    QTextTableFormat tableFormat;
    if (tableStyle)
        tableStyle->applyStyle(tableFormat);

    m_table = cursor.insertTable(3, 3, tableFormat);
    m_table->mergeCells(0, 0, 2, 2);
    if (mergedText.length() > 0) {
        m_table->cellAt(0, 0).firstCursorPosition().insertText(mergedText);
        QTextBlock b2 = m_table->cellAt(0, 0).firstCursorPosition().block();
        while (b2.isValid()) {
            style.applyStyle(b2);
            b2 = b2.next();
        }
    }
    if (topRightText.length() > 0) {
        m_table->cellAt(0, 2).firstCursorPosition().insertText(topRightText);
        QTextBlock b2 = m_table->cellAt(0, 2).firstCursorPosition().block();
        while (b2.isValid()) {
            style.applyStyle(b2);
            b2 = b2.next();
        }
    }
    if (midRightText.length() > 0) {
        m_table->cellAt(1, 2).firstCursorPosition().insertText(midRightText);
        QTextBlock b2 = m_table->cellAt(1, 2).firstCursorPosition().block();
        while (b2.isValid()) {
            style.applyStyle(b2);
            b2 = b2.next();
        }
    }
    if (bottomLeftText.length() > 0) {
        m_table->cellAt(2, 0).firstCursorPosition().insertText(bottomLeftText);
        QTextBlock b2 = m_table->cellAt(2, 0).firstCursorPosition().block();
        while (b2.isValid()) {
            style.applyStyle(b2);
            b2 = b2.next();
        }
    }
    if (bottomMidText.length() > 0) {
        m_table->cellAt(2, 1).firstCursorPosition().insertText(bottomMidText);
        QTextBlock b2 = m_table->cellAt(2, 1).firstCursorPosition().block();
        while (b2.isValid()) {
            style.applyStyle(b2);
            b2 = b2.next();
        }
    }
    if (bottomRightText.length() > 0) {
        m_table->cellAt(2, 2).firstCursorPosition().insertText(bottomRightText);
        QTextBlock b2 = m_table->cellAt(2, 2).firstCursorPosition().block();
        while (b2.isValid()) {
            style.applyStyle(b2);
            b2 = b2.next();
        }
    }
}

QTextBlock TestTableLayout::mergedCellBlock() const
{
    return m_table->cellAt(0, 0).firstCursorPosition().block();
}

QTextBlock TestTableLayout::topRightCellBlock() const
{
    return m_table->cellAt(0, 2).firstCursorPosition().block();
}

QTextBlock TestTableLayout::midRightCellBlock() const
{
    return m_table->cellAt(1, 2).firstCursorPosition().block();
}

QTextBlock TestTableLayout::bottomLeftCellBlock() const
{
    return m_table->cellAt(2, 0).firstCursorPosition().block();
}

QTextBlock TestTableLayout::bottomMidCellBlock() const
{
    return m_table->cellAt(2, 1).firstCursorPosition().block();
}

QTextBlock TestTableLayout::bottomRightCellBlock() const
{
    return m_table->cellAt(2, 2).firstCursorPosition().block();
}

void TestTableLayout::testSetupTest()
{
    setupTest("m", "02", "12", "20", "21", "22");
    m_layout->layout();
    QCOMPARE(mergedCellBlock().text(), QString("m"));
    QCOMPARE(topRightCellBlock().text(), QString("02"));
    QCOMPARE(midRightCellBlock().text(), QString("12"));
    QCOMPARE(bottomLeftCellBlock().text(), QString("20"));
    QCOMPARE(bottomMidCellBlock().text(), QString("21"));
    QCOMPARE(bottomRightCellBlock().text(), QString("22"));
}

void TestTableLayout::testMergedCells()
{
    QTextCursor cursor = setupTest();

    m_table = cursor.insertTable(3, 5);
    m_table->mergeCells(0, 0, 2, 2);
    m_table->mergeCells(0, 2, 3, 1);
    m_table->mergeCells(0, 3, 3, 1);
    m_table->mergeCells(0, 4, 3, 1);
    m_table->mergeCells(2, 0, 1, 1);
    m_table->mergeCells(2, 1, 1, 1);

    m_layout->layout();

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(!provider->m_askedForMoreThenOneArea);
    // check if table is layed out
    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
    }
    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(m_table == p.table, "m_table not found in area 0");
}

void TestTableLayout::testTableTemplateText()
{
    QTextCursor cursor = setupTest();
    auto *header = new KoTableCellStyle;
    header->paragraphStyle()->setForeground(Qt::white);
    header->paragraphStyle()->setFontWeight(QFont::Bold);
    m_styleManager->add(header);
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setFirstRow(header->styleId());
    m_styleManager->add(tableTemplate);

    QTextTableFormat format;
    format.setProperty(KoTableStyle::TableTemplate, tableTemplate->styleId());
    format.setProperty(KoTableStyle::UseFirstRowStyles, true);
    m_table = cursor.insertTable(2, 1, format);
    cursor = m_table->cellAt(0, 0).firstCursorPosition();
    // Properties the text got from its paragraph style don't count as its own.
    auto *paragraphStyle = new KoParagraphStyle;
    paragraphStyle->setForeground(Qt::black);
    m_styleManager->add(paragraphStyle);
    QTextBlock block = cursor.block();
    paragraphStyle->applyStyle(block);
    QTextCharFormat black;
    black.setForeground(Qt::black);
    cursor.insertText(QStringLiteral("Head "), black);
    QTextCharFormat red;
    red.setForeground(Qt::red);
    cursor.insertText(QStringLiteral("red"), red);
    m_table->cellAt(1, 0).firstCursorPosition().insertText(QStringLiteral("Body"));
    m_layout->layout();

    // The template styles the header text, but text formatting set on the text wins.
    const QList<QTextLayout::FormatRange> formats = m_table->cellAt(0, 0).firstCursorPosition().block().layout()->formats();
    QCOMPARE(formats.size(), 2);
    QCOMPARE(formats[0].start, 0);
    QCOMPARE(formats[0].length, 5);
    QCOMPARE(formats[0].format.foreground().color(), QColor(Qt::white));
    QCOMPARE(formats[0].format.fontWeight(), int(QFont::Bold));
    QCOMPARE(formats[1].start, 5);
    QVERIFY(!formats[1].format.hasProperty(QTextFormat::ForegroundBrush));
    QCOMPARE(formats[1].format.fontWeight(), int(QFont::Bold));
    QVERIFY(m_table->cellAt(1, 0).firstCursorPosition().block().layout()->formats().isEmpty());

    // Removing the template drops the formats on the next layout.
    format.clearProperty(KoTableStyle::TableTemplate);
    m_table->setFormat(format);
    m_layout->layout();
    QVERIFY(m_table->cellAt(0, 0).firstCursorPosition().block().layout()->formats().isEmpty());
}

void TestTableLayout::testColumnWidthUndefined()
{
    setupTest("", "", "", "", "", "");
    m_layout->layout();

    QCOMPARE(m_table->columns(), 3);
    QCOMPARE(m_table->rows(), 3);
    QVERIFY(qAbs(m_block.layout()->lineAt(0).width() - 200.0) < ROUNDING);
    QTextLayout *lay = bottomLeftCellBlock().layout();
    QVERIFY(lay);
    QCOMPARE(lay->lineCount(), 1);
    QVERIFY(qAbs(lay->lineAt(0).width() - 200.0 / 3) < ROUNDING);
    lay = bottomMidCellBlock().layout();
    QVERIFY(lay);
    QCOMPARE(lay->lineCount(), 1);
    QVERIFY(qAbs(lay->lineAt(0).width() - 200.0 / 3) < ROUNDING);
    lay = bottomRightCellBlock().layout();
    QVERIFY(lay);
    QCOMPARE(lay->lineCount(), 1);
    QVERIFY(qAbs(lay->lineAt(0).width() - 200.0 / 3) < ROUNDING);
}

void TestTableLayout::testColumnWidthFixed()
{
    KoTableStyle tableStyle;
    tableStyle.setWidth(QTextLength(QTextLength::FixedLength, 150.0));

    setupTest("merged text", "top right text", "mid right text", "bottom left text", "bottom mid text", "bottom right text", &tableStyle);
    KoTableColumnAndRowStyleManager styleManager = KoTableColumnAndRowStyleManager::getManager(m_table);

    KoTableColumnStyle column1style;
    column1style.setColumnWidth(2.3);
    styleManager.setColumnStyle(0, column1style);

    KoTableColumnStyle column2style;
    column2style.setColumnWidth(122.5);
    styleManager.setColumnStyle(1, column2style);

    KoTableColumnStyle column3style;
    column3style.setColumnWidth(362.9);
    styleManager.setColumnStyle(2, column3style);

    m_layout->layout();

    QVERIFY(qAbs(QTextCursor(m_table->parentFrame()).block().layout()->lineAt(0).width() - 200.0) < ROUNDING); // table should grow to 200
    QVERIFY(qAbs(mergedCellBlock().layout()->lineAt(0).width() - 124.8) < ROUNDING);
    QVERIFY(qAbs(topRightCellBlock().layout()->lineAt(0).width() - 362.9) < ROUNDING);
    QVERIFY(qAbs(bottomLeftCellBlock().layout()->lineAt(0).width() - 2.3) < ROUNDING);
    QVERIFY(qAbs(bottomMidCellBlock().layout()->lineAt(0).width() - 122.5) < ROUNDING);
    QVERIFY(qAbs(bottomRightCellBlock().layout()->lineAt(0).width() - 362.9) < ROUNDING);
}

void TestTableLayout::testColumnWidthFixedZero()
{
    setupTest("merged text", "top right text", "mid right text", "bottom left text", "bottom mid text", "bottom right text");
    KoTableColumnAndRowStyleManager styleManager = KoTableColumnAndRowStyleManager::getManager(m_table);

    KoTableColumnStyle column1style;
    column1style.setColumnWidth(0.0);
    styleManager.setColumnStyle(0, column1style);

    KoTableColumnStyle column2style;
    column2style.setColumnWidth(120.5);
    styleManager.setColumnStyle(1, column2style);

    KoTableColumnStyle column3style;
    column3style.setColumnWidth(0.1);
    styleManager.setColumnStyle(2, column3style);

    m_layout->layout();

    QVERIFY(qAbs(mergedCellBlock().layout()->lineAt(0).width() - 120.5) < ROUNDING);
    QVERIFY(qAbs(topRightCellBlock().layout()->lineAt(0).width() - 0.1) < ROUNDING);
    // FIXME QVERIFY(qAbs(bottomLeftCellBlock().layout()->lineAt(0).width() - 0.0) < ROUNDING);
    QVERIFY(qAbs(bottomMidCellBlock().layout()->lineAt(0).width() - 120.5) < ROUNDING);
    // FIXME QVERIFY(qAbs(bottomRightCellBlock().layout()->lineAt(0).width() - 0.0) < ROUNDING);
}

void TestTableLayout::testColumnWidthFixedShrink()
{
    KoTableStyle tableStyle;
    // tableStyle.setWidth(QTextLength(QTextLength::FixedLength, 200.0)); // no table-width defined

    setupTest("merged text", "top right text", "mid right text", "bottom left text", "bottom mid text", "bottom right text", &tableStyle);
    KoTableColumnAndRowStyleManager styleManager = KoTableColumnAndRowStyleManager::getManager(m_table);

    KoTableColumnStyle column1style;
    column1style.setColumnWidth(2.3);
    styleManager.setColumnStyle(0, column1style);

    KoTableColumnStyle column2style;
    column2style.setColumnWidth(122.5);
    styleManager.setColumnStyle(1, column2style);

    KoTableColumnStyle column3style;
    column3style.setColumnWidth(362.9);
    styleManager.setColumnStyle(2, column3style);

    m_layout->layout();

    QVERIFY(qAbs(QTextCursor(m_table->parentFrame()).block().layout()->lineAt(0).width() - 200.0) < ROUNDING); // table should grow to 200
    QVERIFY(qAbs(mergedCellBlock().layout()->lineAt(0).width() - 26.5938) < ROUNDING);
    QVERIFY(qAbs(topRightCellBlock().layout()->lineAt(0).width() - 267) < ROUNDING);
    QVERIFY(qAbs(bottomMidCellBlock().layout()->lineAt(0).width() - 26.5938) < ROUNDING);
    QVERIFY(qAbs(bottomRightCellBlock().layout()->lineAt(0).width() - 267) < ROUNDING);
}

void TestTableLayout::testColumnWidthRelative()
{
    setupTest("merged text", "top right text", "mid right text", "bottom left text", "bottom mid text", "bottom right text");
    KoTableColumnAndRowStyleManager styleManager = KoTableColumnAndRowStyleManager::getManager(m_table);

    KoTableColumnStyle column1style;
    column1style.setRelativeColumnWidth(0.2);
    styleManager.setColumnStyle(0, column1style);

    KoTableColumnStyle column2style;
    column2style.setRelativeColumnWidth(0.5);
    styleManager.setColumnStyle(1, column2style);

    KoTableColumnStyle column3style;
    column3style.setRelativeColumnWidth(0.1);
    styleManager.setColumnStyle(2, column3style);

    m_layout->layout();

    QVERIFY(qAbs(mergedCellBlock().layout()->lineAt(0).width() - 200.0 * 0.2 - 200.0 * 0.5) < ROUNDING);
    QVERIFY(qAbs(topRightCellBlock().layout()->lineAt(0).width() - 200.0 * 0.1) < ROUNDING);
    QVERIFY(qAbs(bottomLeftCellBlock().layout()->lineAt(0).width() - 200.0 * 0.2) < ROUNDING);
    QVERIFY(qAbs(bottomMidCellBlock().layout()->lineAt(0).width() - 200.0 * 0.5) < ROUNDING);
    QVERIFY(qAbs(bottomRightCellBlock().layout()->lineAt(0).width() - 200.0 * 0.1) < ROUNDING);
}

void TestTableLayout::testRowHeightFixed()
{
    KoTableStyle tableStyle;

    setupTest("merged text", "top right text", "mid right text", "bottom left text", "bottom mid text", "bottom right text", &tableStyle);
    KoTableColumnAndRowStyleManager styleManager = KoTableColumnAndRowStyleManager::getManager(m_table);
    KoTableRowStyle row1style;
    row1style.setRowHeight(3.2);
    styleManager.setRowStyle(1, row1style);

    m_layout->layout();

    QVERIFY(!dynamic_cast<MockRootAreaProvider *>(m_layout->provider())->m_askedForMoreThenOneArea);
    // QVERIFY(qAbs(mergedCellBlock().layout()->lineAt(0).height() - 14) < ROUNDING);
}

void TestTableLayout::testRowHeightMinimum()
{
    KoTableStyle tableStyle;

    setupTest("merged text", "top right text", "mid right text", "bottom left text", "bottom mid text", "bottom right text", &tableStyle);
    KoTableColumnAndRowStyleManager styleManager = KoTableColumnAndRowStyleManager::getManager(m_table);
    KoTableRowStyle row1style;
    row1style.setMinimumRowHeight(3.2);
    styleManager.setRowStyle(1, row1style);

    m_layout->layout();

    QVERIFY(!dynamic_cast<MockRootAreaProvider *>(m_layout->provider())->m_askedForMoreThenOneArea);
    // QVERIFY(qAbs(mergedCellBlock().layout()->lineAt(0).height() - 14) < ROUNDING);
}

QTextTable *TestTableLayout::addTable(QTextCursor cursor, int rows, int columns, KoTableStyle *tableStyle)
{
    KoParagraphStyle style;
    style.setStyleId(101); // needed to do manually since we don't use the stylemanager
    style.applyStyle(m_block);
    QTextTableFormat tableFormat;
    if (tableStyle) {
        tableStyle->applyStyle(tableFormat);
    }
    QTextTable *table = cursor.insertTable(rows, columns, tableFormat);
    for (int r = 0; r < table->rows(); ++r) {
        for (int c = 0; c < table->columns(); ++c) {
            QString s = QString("Cell %1, %2").arg(r, c);
            table->cellAt(r, c).firstCursorPosition().insertText(s);
            QTextBlock b2 = table->cellAt(r, c).firstCursorPosition().block();
            while (b2.isValid()) {
                style.applyStyle(b2);
                b2 = b2.next();
            }
        }
    }
    return table;
}

void TestTableLayout::testOneTableNeedsTwoRootAreas()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 6, 3);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 90));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET);
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    QCOMPARE(provider->m_areas.count(), 2);

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");

    // table2 starts in first area and continues into second area
    point = provider->area(1)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET);
    p = provider->area(1)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 1");
}

void TestTableLayout::testTwoTablesNeedsTwoRootAreas()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 2, 3);
    QTextTable *table2 = addTable(c, 3, 3);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 90));

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET);
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
        if (table2 == p.table)
            qInfo() << "table2 is in area" << i;
        else
            qInfo() << "table2 is not in area" << i;
    }

    QCOMPARE(provider->m_areas.count(), 2);

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");

    // table2 starts in first area and continues into second area
    point = provider->area(1)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET);
    p = provider->area(1)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table2 == p.table, "table2 not found in area 1");
}

void TestTableLayout::testMergedRowsSpansAreas()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 6, 3);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 90));
    provider->maxPosition = 10; // guard against loop

    table1->mergeCells(0, 0, 2, 1);
    table1->mergeCells(0, 1, 2, 1);
    table1->mergeCells(0, 2, 2, 1);

    table1->mergeCells(2, 0, 2, 1);
    table1->mergeCells(2, 1, 2, 1);
    table1->mergeCells(2, 2, 2, 1);

    table1->mergeCells(4, 0, 2, 1);
    table1->mergeCells(4, 1, 2, 1);
    table1->mergeCells(4, 2, 2, 1);

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
    }
    // should be room in two areas (it is if cells are not merged)
    QCOMPARE(provider->m_areas.count(), 2);

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");

    point = provider->area(1)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET);
    p = provider->area(1)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 1");
}

void TestTableLayout::testMergedRowsSpansAreas2()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 10, 3);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 110));
    provider->maxPosition = 10; // guard against loop

    table1->mergeCells(0, 0, 2, 1);
    table1->mergeCells(0, 1, 2, 1);
    table1->mergeCells(0, 2, 2, 1);

    table1->mergeCells(2, 0, 2, 1);
    table1->mergeCells(2, 1, 2, 1);
    table1->mergeCells(2, 2, 2, 1);

    table1->mergeCells(4, 0, 2, 1);
    table1->mergeCells(4, 1, 2, 1);
    table1->mergeCells(4, 2, 2, 1);

    table1->mergeCells(6, 0, 2, 1);
    table1->mergeCells(6, 1, 2, 1);
    table1->mergeCells(6, 2, 2, 1);

    table1->mergeCells(8, 0, 2, 1);
    table1->mergeCells(8, 1, 2, 1);
    table1->mergeCells(8, 2, 2, 1);

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
    }
    QVERIFY2(provider->m_areas.count() <= 5, "Table should fit in max 5 areas, possibly in 3");

    // check if table is layed out at all
    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testTwoTablesMergedRowsSpansAreas()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 4, 3);
    QTextTable *table2 = addTable(c, 3, 3);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRectF(100, 100, 200, scaled(90)));
    provider->maxPosition = 10; // guard against loop

    table2->mergeCells(0, 0, 2, 1);
    table2->mergeCells(0, 1, 2, 1);
    table2->mergeCells(0, 2, 2, 1);

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
    }

    QCOMPARE(provider->m_areas.count(), 2);

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");

    // intention: there should not be room left for another row in area 0, so table2 should start in next area
    point = provider->area(0)->referenceRect().bottomLeft() + QPointF(0., -TABLE_OFFSET);
    p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table2 != p.table, "table2 found in area 0, possibly due font size");

    point = provider->area(1)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET);
    p = provider->area(1)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table2 == p.table, "table2 not found in area 1");
}

void TestTableLayout::testTwoTablesMergedRowsSpansThreeAreas()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 4, 3);
    QTextTable *table2 = addTable(c, 8, 3); // should need 2 areas

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRectF(100, 100, 200, scaled(90)));
    provider->maxPosition = 10; // guard against loop

    table2->mergeCells(0, 0, 2, 1);
    table2->mergeCells(0, 1, 2, 1);
    table2->mergeCells(0, 2, 2, 1);

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
    }

    QCOMPARE(provider->m_areas.count(), 3);

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");

    // intention: there should not be room left for another row in area 0, so table2 should start in next area
    point = provider->area(0)->referenceRect().bottomLeft() + QPointF(0., -TABLE_OFFSET);
    p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table2 != p.table, "table2 found in area 0, possibly due font size");

    point = provider->area(1)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET);
    p = provider->area(1)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table2 == p.table, "table2 not found in area 1");

    point = provider->area(2)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET);
    p = provider->area(2)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table2 == p.table, "table2 not found in area 2");
}

void TestTableLayout::testRowHeightLargerThanAreaHeight()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 1, 3);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 22));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET);
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    // Atm. a table row larger than the area will result in the creation of three areas,
    // and the table is not placed in any of them.

    QEXPECT_FAIL("", "TODO: Table shall be placed in area 0 & 1", Continue);
    QVERIFY2(provider->m_areas.count() == 1, "Table should have been placed in area 0");

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QEXPECT_FAIL("", "TODO: Table shall be placed in area 0 & 1", Continue);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testSingleHeaderRow()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 1, 3);
    QTextTableFormat f;
    f.setHeaderRowCount(1);
    table1->setFormat(f);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 100));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET);
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    QVERIFY2(provider->m_areas.count() == 1, "Table should have been placed in area 0");

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testMultipleHeaderRows()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 2, 3);
    QTextTableFormat f;
    f.setHeaderRowCount(2);
    table1->setFormat(f);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 100));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET);
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    QVERIFY2(provider->m_areas.count() == 1, "Table should have been placed in area 0");

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testTableWithSingleHeaderRow()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 2, 3);
    QTextTableFormat f;
    f.setHeaderRowCount(1);
    table1->setFormat(f);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 100));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., (i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET));
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    QVERIFY2(provider->m_areas.count() == 1, "Table should have been placed in area 0");

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testTableWithMultipleHeaderRow()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 3, 3);
    QTextTableFormat f;
    f.setHeaderRowCount(2);
    table1->setFormat(f);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 100));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., (i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET));
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    QVERIFY2(provider->m_areas.count() == 1, "Table should have been placed in area 0");

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testHeaderRowHeightLargerThanAreaHeight()
{
    QTextCursor c = setupTest();
    QTextTable *table1 = addTable(c, 1, 3);
    QTextTableFormat f;
    f.setHeaderRowCount(1);
    table1->setFormat(f);

    MockRootAreaProvider *provider = dynamic_cast<MockRootAreaProvider *>(m_layout->provider());
    QVERIFY(provider);
    provider->setSuggestedRect(QRect(100, 100, 200, 20));
    provider->maxPosition = 10; // guard against loop

    m_layout->layout();

    for (int i = 0; i < provider->m_areas.count(); ++i) {
        qInfo() << "area:" << i << "referenceRect:" << provider->area(i)->referenceRect();
        QPointF point = provider->area(i)->referenceRect().topLeft() + QPointF(0., (i == 0 ? TABLE_OFFSET_FIRST_AREA : TABLE_OFFSET));
        KoPointedAt p = provider->area(i)->hitTest(point, Qt::FuzzyHit);
        if (table1 == p.table)
            qInfo() << "table1 is in area" << i;
        else
            qInfo() << "table1 is not in area" << i;
    }

    // Atm. a table row larger than the area will result in the creation of three areas,
    // and the table is not placed in any of them.

    QEXPECT_FAIL("", "TODO: Table shall be placed in area 0 & 1", Continue);
    QVERIFY2(provider->m_areas.count() == 2, "Table should have been placed in area 0 & 1");

    QPointF point = provider->area(0)->referenceRect().topLeft() + QPointF(0., TABLE_OFFSET_FIRST_AREA);
    KoPointedAt p = provider->area(0)->hitTest(point, Qt::FuzzyHit);
    QEXPECT_FAIL("", "TODO: Table shall be placed in area 0 & 1", Continue);
    QVERIFY2(table1 == p.table, "table1 not found in area 0");
}

void TestTableLayout::testHiddenGroups()
{
    auto cursor = setupTest();
    auto *table = cursor.insertTable(4, 4);
    table->mergeCells(1, 0, 2, 1);
    table->mergeCells(3, 1, 1, 2);
    using Manager = KoTableColumnAndRowStyleManager;
    using Range = Manager::StructureRange;
    Manager::setStructure(table, Qt::Vertical, {{1, 2, Range::HiddenGroup}});
    Manager::setStructure(table, Qt::Horizontal, {{1, 2, Range::HiddenGroup}});
    table->cellAt(1, 0).firstCursorPosition().insertText(QStringLiteral("Vertical span"));
    table->cellAt(3, 1).firstCursorPosition().insertText(QStringLiteral("Horizontal span"));
    table->cellAt(1, 3).firstCursorPosition().insertText(QStringLiteral("Hidden row"));
    table->cellAt(0, 1).firstCursorPosition().insertText(QStringLiteral("Hidden column"));

    m_provider->setSuggestedRect(QRectF(0, 0, 400, 500));
    m_layout->layout();
    const auto *area = m_provider->area();
    QVERIFY(area);

    QString visibleText;
    const auto characters = area->generateCharAreaInfos();
    for (const auto &info : characters) {
        if (info.character.isLetter()) {
            QCOMPARE(area->hitTest(info.rect.center(), Qt::FuzzyHit).table, table);
        }
        visibleText.append(info.character);
    }
    QVERIFY(visibleText.contains(QStringLiteral("Vertical span")));
    QVERIFY(visibleText.contains(QStringLiteral("Horizontal span")));
    QVERIFY(!visibleText.contains(QStringLiteral("Hidden")));

    Manager::setStructure(table, Qt::Vertical, {{0, 4, Range::HiddenGroup}});
    m_layout->layout();
    const auto hiddenCharacters = m_provider->area()->generateCharAreaInfos();
    for (const auto &info : hiddenCharacters) {
        QVERIFY(!info.character.isLetter());
    }
}

void TestTableLayout::testKeepTableTogether()
{
    auto cursor = setupTest();
    cursor.insertText(QStringLiteral("Before table"));
    QTextTableFormat format;
    format.setProperty(KoTableStyle::MayBreakBetweenRows, false);
    auto *table = cursor.insertTable(2, 1, format);
    table->cellAt(0, 0).firstCursorPosition().insertText(QStringLiteral("First row"));
    table->cellAt(1, 0).firstCursorPosition().insertText(QStringLiteral("Second row"));

    m_provider->setSuggestedRect(QRectF(0, 0, 400, scaled(32)));
    m_provider->maxPosition = 10;
    bool newArea = false;
    auto *page = m_provider->provide(m_layout, RootAreaConstraint(), 0, &newArea);
    page->setAcceptsPageBreak(true);
    m_layout->layout();
    const auto *next = page->nextStartOfArea();
    QVERIFY(next);
    QCOMPARE(next->it.currentFrame(), static_cast<QTextFrame *>(table));
    QVERIFY(!next->currentTableIterator);
    QVERIFY(m_provider->area(1));

    format = table->format();
    format.setProperty(KoTableStyle::MayBreakBetweenRows, true);
    table->setFormat(format);
    m_layout->layout();
    next = page->nextStartOfArea();
    QVERIFY(next->currentTableIterator);
    QCOMPARE(next->currentTableIterator->row, 1);
}

void TestTableLayout::testRepeatedGroupHeaders()
{
    using Manager = KoTableColumnAndRowStyleManager;
    using Range = Manager::StructureRange;
    const int rows = 15;

    for (int height = 70; height <= 160; height += 9) {
        auto cursor = setupTest();
        auto *table = cursor.insertTable(rows, 2);
        auto manager = Manager::getManager(table);
        KoTableRowStyle rowStyle;
        rowStyle.setRowHeight(20);
        for (int row = 0; row < rows; ++row) {
            manager.setRowStyle(row, rowStyle);
            table->cellAt(row, 0).firstCursorPosition().insertText(QStringLiteral("R%1").arg(row));
        }
        Manager::setStructure(table, Qt::Vertical, {{0, 1, Range::Header}, {3, 12, Range::Group}, {3, 4, Range::Header}});

        m_provider->setSuggestedRect(QRectF(0, 0, 200, height));
        m_provider->maxPosition = 30;
        m_layout->layout();
        QVERIFY(m_provider->m_areas.count() > 2);

        int nextRow = 0;
        const auto areas = areaTokens(m_provider);
        for (int i = 0; i < areas.size(); ++i) {
            const auto &tokens = areas[i];
            if (tokens.isEmpty()) {
                QCOMPARE(nextRow, rows);
                continue;
            }
            int bodyStart = 0;
            if (i > 0) {
                QCOMPARE(tokens.first().text, QStringLiteral("R0"));
                bodyStart = 1;
                if (tokens.size() > 2 && tokens[1].text == QStringLiteral("R3") && rowOf(tokens[2]) == nextRow) {
                    bodyStart = 2;
                }
                const bool inGroup = nextRow > 3 && nextRow < 12;
                QVERIFY2(inGroup == (bodyStart == 2), qPrintable(QStringLiteral("height %1, area %2: %3").arg(height).arg(i).arg(texts(tokens).join(u' '))));

                // Repeated rows are stacked above the first row of the area and hit test to their own cells.
                for (int j = 0; j < bodyStart; ++j) {
                    QVERIFY(tokens[j].rect.bottom() <= tokens[bodyStart].rect.top());
                    const auto pointedAt = m_provider->area(i)->hitTest(tokens[j].rect.center(), Qt::FuzzyHit);
                    QCOMPARE(table->cellAt(pointedAt.position).row(), rowOf(tokens[j]));
                }
            }
            for (int j = bodyStart; j < tokens.size(); ++j) {
                QCOMPARE(rowOf(tokens[j]), nextRow++);
            }
            // A header row never ends an area without the row that follows it.
            if (nextRow < rows) {
                QVERIFY2(nextRow - 1 != 0 && nextRow - 1 != 3,
                         qPrintable(QStringLiteral("height %1, area %2: %3").arg(height).arg(i).arg(texts(tokens).join(u' '))));
            }
        }
        QCOMPARE(nextRow, rows);
    }
}

void TestTableLayout::testRepeatedHeaderOutlivesRelayout()
{
    auto cursor = setupTest();
    auto *table = cursor.insertTable(10, 1);
    auto manager = KoTableColumnAndRowStyleManager::getManager(table);
    KoTableRowStyle rowStyle;
    rowStyle.setRowHeight(20);
    for (int row = 0; row < 10; ++row) {
        manager.setRowStyle(row, rowStyle);
        table->cellAt(row, 0).firstCursorPosition().insertText(QStringLiteral("R%1").arg(row));
    }
    KoTableColumnAndRowStyleManager::setStructure(table, Qt::Vertical, {{0, 1, KoTableColumnAndRowStyleManager::StructureRange::Header}});

    m_provider->setSuggestedRect(QRectF(0, 0, 200, 100));
    m_provider->maxPosition = 10;
    m_layout->layout();
    QVERIFY(m_provider->m_areas.count() > 1);
    QCOMPARE(texts(areaTokens(m_provider)[1]).first(), QStringLiteral("R0"));

    // Lay out only the first page again, as when the layout pauses: the second page must
    // still be safe to paint with the header it repeats.
    m_layout->setContinuousLayout(false);
    m_provider->area(0)->setDirty();
    m_layout->layout();
    QImage image(200, 100, QImage::Format_ARGB32);
    QPainter painter(&image);
    KoTextDocumentLayout::PaintContext context;
    m_provider->area(1)->paint(&painter, context);
    QCOMPARE(texts(areaTokens(m_provider)[1]).first(), QStringLiteral("R0"));
}

void TestTableLayout::testSoftPageBreakAcrossMergedCells()
{
    auto cursor = setupTest();
    cursor.insertText(QStringLiteral("Before table"));
    QTextTableFormat format;
    format.setProperty(KoTableStyle::SoftPageBreakRows, QVariant::fromValue(QList<int>{2}));
    auto *table = cursor.insertTable(4, 2, format);
    table->mergeCells(1, 0, 3, 1);
    for (int row = 0; row < 4; ++row) {
        table->cellAt(row, 1).firstCursorPosition().insertText(QStringLiteral("R%1").arg(row));
    }
    auto tall = table->cellAt(1, 1).lastCursorPosition();
    tall.insertBlock();
    tall.insertText(QStringLiteral("X1"));
    auto merged = table->cellAt(1, 0).firstCursorPosition();
    merged.insertText(QStringLiteral("M1"));
    for (int i = 2; i <= 6; ++i) {
        merged.insertBlock();
        merged.insertText(QStringLiteral("M%1").arg(i));
    }

    m_provider->setSuggestedRect(QRectF(0, 0, 400, 170));
    m_provider->maxPosition = 10;
    bool newArea = false;
    m_provider->provide(m_layout, RootAreaConstraint(), 0, &newArea)->setAcceptsPageBreak(true);
    m_layout->layout();

    const auto areas = areaTokens(m_provider);
    QVERIFY(areas.size() >= 2);
    const auto first = texts(areas[0]);
    const auto second = texts(areas[1]);
    QVERIFY2(first.contains(QStringLiteral("R1")) && !first.contains(QStringLiteral("R2")), qPrintable(first.join(u' ')));
    QVERIFY2(second.contains(QStringLiteral("R2")) && second.contains(QStringLiteral("R3")), qPrintable(second.join(u' ')));
    QVERIFY2(first.contains(QStringLiteral("M1")), qPrintable(first.join(u' ') + QLatin1String(" / ") + second.join(u' ')));
    QVERIFY(second.contains(QStringLiteral("M6")));
    QCOMPARE((first + second).filter(QRegularExpression(QStringLiteral("^M"))).size(), 6);
}

void TestTableLayout::testStaleSoftPageBreak()
{
    auto cursor = setupTest();
    cursor.insertText(QStringLiteral("Before table"));
    QTextTableFormat format;
    format.setProperty(KoTableStyle::SoftPageBreakRows, QVariant::fromValue(QList<int>{0, 2}));
    auto *table = cursor.insertTable(4, 1, format);
    for (int row = 0; row < 4; ++row) {
        table->cellAt(row, 0).firstCursorPosition().insertText(QStringLiteral("R%1").arg(row));
    }

    // Saved breaks far above the bottom of the page come from an older layout.
    m_provider->setSuggestedRect(QRectF(0, 0, 400, 500));
    m_provider->maxPosition = 10;
    bool newArea = false;
    m_provider->provide(m_layout, RootAreaConstraint(), 0, &newArea)->setAcceptsPageBreak(true);
    m_layout->layout();

    const auto areas = areaTokens(m_provider);
    QCOMPARE(areas.size(), 1);
    QCOMPARE(texts(areas[0]), (QStringList{QStringLiteral("R0"), QStringLiteral("R1"), QStringLiteral("R2"), QStringLiteral("R3")}));
}

void TestTableLayout::testRowTallerThanArea()
{
    auto cursor = setupTest();
    auto *table = cursor.insertTable(3, 1);
    for (int row = 0; row < 3; ++row) {
        table->cellAt(row, 0).firstCursorPosition().insertText(QStringLiteral("R%1").arg(row));
    }
    KoTableRowStyle tall;
    tall.setMinimumRowHeight(500);
    KoTableColumnAndRowStyleManager::getManager(table).setRowStyle(1, tall);

    m_provider->setSuggestedRect(QRectF(0, 0, 200, 200));
    m_provider->maxPosition = 10;
    m_layout->layout();

    QStringList found;
    for (const auto &tokens : areaTokens(m_provider)) {
        found += texts(tokens);
    }
    QCOMPARE(found, QStringList({QStringLiteral("R0"), QStringLiteral("R1"), QStringLiteral("R2")}));
    QVERIFY(m_provider->m_areas.count() <= 3);
}

void TestTableLayout::testKeepRowTogether()
{
    for (const bool keepTogether : {false, true}) {
        bool split = false;
        // From 140 on the row fits on a page of its own.
        for (int height = 140; height <= 240; height += 5) {
            auto cursor = setupTest();
            cursor.insertText(QStringLiteral("Before table"));
            auto *table = cursor.insertTable(3, 1);
            for (int row = 0; row < 3; ++row) {
                table->cellAt(row, 0).firstCursorPosition().insertText(QStringLiteral("R%1").arg(row));
            }
            auto cell = table->cellAt(1, 0).lastCursorPosition();
            for (int i = 1; i <= 8; ++i) {
                cell.insertBlock();
                cell.insertText(QStringLiteral("K%1").arg(i));
            }
            KoTableRowStyle rowStyle;
            rowStyle.setKeepTogether(keepTogether);
            KoTableColumnAndRowStyleManager::getManager(table).setRowStyle(1, rowStyle);

            m_provider->setSuggestedRect(QRectF(0, 0, 200, scaled(height)));
            m_provider->maxPosition = 20;
            m_layout->layout();

            int rowAreas = 0;
            for (const auto &tokens : areaTokens(m_provider)) {
                const auto words = texts(tokens);
                rowAreas += words.contains(QStringLiteral("R1")) || words.contains(QStringLiteral("K8"));
                if (keepTogether && words.contains(QStringLiteral("R1"))) {
                    QVERIFY2(words.contains(QStringLiteral("K8")), qPrintable(QStringLiteral("height %1: %2").arg(height).arg(words.join(u' '))));
                }
            }
            split |= rowAreas > 1;
        }
        QCOMPARE(split, !keepTogether);
    }
}

QTEST_MAIN(TestTableLayout)
