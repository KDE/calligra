// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "MockPart.h"

#include <KoStore.h>

#include <core/Cell.h>
#include <core/Map.h>
#include <core/Sheet.h>
#include <part/Doc.h>
#include <ui/commands/PivotTableCommand.h>

#include <kundo2stack.h>

#include <QMap>
#include <QTemporaryDir>
#include <QTest>
#include <QXmlStreamReader>

#include <memory>

using namespace Calligra::Sheets;
using namespace Qt::StringLiterals;

class TestPivotTable : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void roundTrip();
    void libreOfficeFixtures_data();
    void libreOfficeFixtures();
};

void TestPivotTable::libreOfficeFixtures_data()
{
    QTest::addColumn<QString>("fileName");
    QTest::newRow("pivot table") << QStringLiteral("PivotTableExample.ods");
    QTest::newRow("pivot chart") << QStringLiteral("PivotChartRoundTrip.ods");
}

void TestPivotTable::libreOfficeFixtures()
{
    QFETCH(QString, fileName);

    const QString path = QStringLiteral(PIVOT_TEST_DATA_DIR) + QLatin1Char('/') + fileName;
    std::unique_ptr<KoStore> store(KoStore::createStore(path, KoStore::Read));
    QVERIFY(store);
    QVERIFY(store->open(QStringLiteral("content.xml")));
    const QByteArray content = store->device()->readAll();
    store->close();

    constexpr auto tableNamespace = "urn:oasis:names:tc:opendocument:xmlns:table:1.0"_L1;
    constexpr auto officeNamespace = "urn:oasis:names:tc:opendocument:xmlns:office:1.0"_L1;
    QXmlStreamReader xml(content);
    QString currentTable;
    QString currentCategory;
    int row = 0;
    int column = 0;
    int sourceCells = 0;
    bool hasPivotDefinition = false;
    QMap<QString, double> referenceExpenses;
    QMap<QString, double> referenceRevenue;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.namespaceUri() != tableNamespace)
            continue;
        if (xml.name() == "table"_L1) {
            currentTable = xml.attributes().value(tableNamespace, "name"_L1).toString();
            row = 0;
        } else if (xml.name() == "data-pilot-table"_L1) {
            hasPivotDefinition = true;
        } else if (xml.name() == "table-row"_L1) {
            ++row;
            column = 0;
        } else if (xml.name() == "table-cell"_L1) {
            ++column;
            const auto attributes = xml.attributes();
            const QString rawValue = attributes.value(officeNamespace, "value"_L1).toString();
            const QString textValue = xml.readElementText(QXmlStreamReader::IncludeChildElements);
            if (currentTable == "Sheet 1"_L1 && !textValue.isEmpty()) {
                ++sourceCells;
            } else if (currentTable == "Sheet Pivot Table"_L1 && row >= 3) {
                if (column == 1) {
                    currentCategory = textValue;
                } else if (column == 2) {
                    referenceExpenses.insert(currentCategory, rawValue.toDouble());
                } else if (column == 3) {
                    referenceRevenue.insert(currentCategory, rawValue.toDouble());
                }
            }
        }
    }
    QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
    QVERIFY(sourceCells > 100);
    QVERIFY(hasPivotDefinition);
    QCOMPARE(referenceExpenses.size(), 3);
    QCOMPARE(referenceRevenue.size(), 3);

    // Baselines from LibreOffice's cached pivot output. The file's DataPilot
    // definition is retained here for future import compatibility work.
    QVERIFY(qAbs(referenceExpenses.value(QStringLiteral("Big")) - 10162.0331389962) < 0.001);
    QVERIFY(qAbs(referenceExpenses.value(QStringLiteral("Medium")) - 16614.5230631659) < 0.001);
    QVERIFY(qAbs(referenceExpenses.value(QStringLiteral("Small")) - 27944.1461012301) < 0.001);
    QVERIFY(qAbs(referenceRevenue.value(QStringLiteral("Big")) - 101879.458078991) < 0.001);
    QVERIFY(qAbs(referenceRevenue.value(QStringLiteral("Medium")) - 178636.929704345) < 0.001);
    QVERIFY(qAbs(referenceRevenue.value(QStringLiteral("Small")) - 314626.484864214) < 0.001);
}

void TestPivotTable::roundTrip()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString fileName = temp.filePath(QStringLiteral("pivot.ods"));

    Doc doc(new MockPart);
    Map *map = doc.map();
    auto *source = static_cast<Sheet *>(map->createSheet(QStringLiteral("Source data")));
    auto *target = static_cast<Sheet *>(map->createSheet(QStringLiteral("Report")));
    map->addSheet(source);
    map->addSheet(target);

    // Use an offset source range and two grouping fields.
    const QList<QList<Value>> records{
        {Value("Team"), Value("Quarter"), Value("Sales")},
        {Value("A"), Value("Q1"), Value(2)},
        {Value("A"), Value("Q2"), Value(3)},
        {Value("B"), Value("Q1"), Value(5)},
        {Value("A"), Value("Q1"), Value(4)},
    };
    for (qsizetype row = 0; row < records.size(); ++row) {
        for (qsizetype column = 0; column < records[row].size(); ++column)
            Cell(source, column + 3, row + 4).setCellValue(records[row][column]);
    }

    PivotTable definition;
    definition.sourceSheet = source;
    definition.sourceRange = QRect(3, 4, 3, 5);
    definition.rowField = 0;
    definition.columnField = 1;
    definition.valueField = 2;
    const Value before = definition.summarize();
    QVERIFY(before.isArray());
    QCOMPARE(before.element(1, 1).asInteger(), 6);
    QCOMPARE(before.element(2, 1).asInteger(), 3);
    QCOMPARE(before.element(3, 3).asInteger(), 14);

    PivotTable other = definition;
    other.function = PivotTable::Function::Average;
    QCOMPARE(double(other.summarize().element(3, 3).asFloat()), 3.5);
    other.function = PivotTable::Function::Count;
    QCOMPARE(other.summarize().element(3, 3).asInteger(), 4);
    other.function = PivotTable::Function::Minimum;
    QCOMPARE(other.summarize().element(3, 3).asInteger(), 2);
    other.function = PivotTable::Function::Maximum;
    QCOMPARE(other.summarize().element(3, 3).asInteger(), 5);

    auto *create = new PivotTableCommand(target, definition, before);
    QVERIFY(create->canUpdate());
    map->addCommand(create);
    QVERIFY(source->setSheetName(QStringLiteral("Renamed source")));
    doc.setOutputMimeType("application/vnd.oasis.opendocument.spreadsheet");
    QVERIFY2(doc.saveNativeFormat(fileName), qPrintable(doc.errorMessage()));

    Doc reloaded(new MockPart);
    reloaded.setUrl(QUrl::fromLocalFile(fileName));
    QVERIFY2(reloaded.loadNativeFormat(fileName), qPrintable(reloaded.errorMessage()));
    auto *reopened = static_cast<Sheet *>(reloaded.map()->findSheet(QStringLiteral("Report")));
    QVERIFY(reopened && reopened->pivotTable());
    const PivotTable pivot = *reopened->pivotTable();
    QVERIFY(pivot.isValid());
    QCOMPARE(pivot.outputSize, QSize(4, 4));
    QCOMPARE(pivot.sourceSheet->sheetName(), QStringLiteral("Renamed source"));
    QCOMPARE(pivot.sourceRange, definition.sourceRange);
    QCOMPARE(pivot.summarize().element(3, 3).asInteger(), 14);

    Cell(pivot.sourceSheet, 5, 5).setCellValue(Value(7));
    Cell(pivot.sourceSheet, 3, 7).setCellValue(Value("A"));
    const Value refreshed = pivot.summarize();
    QCOMPARE(refreshed.rows(), 3u);
    QCOMPARE(refreshed.element(1, 1).asInteger(), 16);
    QCOMPARE(refreshed.element(3, 2).asInteger(), 19);

    auto *refresh = new PivotTableCommand(reopened, pivot, refreshed);
    QVERIFY(refresh->canUpdate());
    reloaded.map()->addCommand(refresh);
    QCOMPARE(Cell(reopened, 4, 3).value().asInteger(), 19);
    QVERIFY(Cell(reopened, 4, 4).isEmpty());
    QCOMPARE(reopened->pivotTable()->outputSize, QSize(4, 3));

    reloaded.undoStack()->undo();
    QCOMPARE(Cell(reopened, 4, 4).value().asInteger(), 14);
    QCOMPARE(reopened->pivotTable()->outputSize, QSize(4, 4));

    reloaded.undoStack()->redo();
    QVERIFY(Cell(reopened, 4, 4).isEmpty());
    Cell(reopened, 4, 4).setCellValue(Value("Keep"));
    Cell(pivot.sourceSheet, 3, 7).setCellValue(Value("B"));
    PivotTableCommand blocked(reopened, pivot, pivot.summarize());
    QVERIFY(!blocked.canUpdate());
    QCOMPARE(Cell(reopened, 4, 4).value().asString(), QStringLiteral("Keep"));
}

QTEST_MAIN(TestPivotTable)
#include "TestPivotTable.moc"
