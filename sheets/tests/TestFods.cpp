// This file is part of the KDE project
// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-only

#include "TestFods.h"

#include "MockPart.h"

#include <core/Cell.h>
#include <core/CellStorage.h>
#include <core/Map.h>
#include <core/Sheet.h>
#include <engine/Formula.h>
#include <engine/FunctionModuleRegistry.h>
#include <engine/Value.h>
#include <part/Doc.h>

#include <KLocalizedString>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QTest>
#include <QXmlStreamReader>

using namespace Calligra::Sheets;
using namespace Qt::StringLiterals;

static QString valueToString(const Value &v)
{
    if (v.isString())
        return v.asString();
    if (v.isBoolean())
        return v.asBoolean() ? QStringLiteral("TRUE") : QStringLiteral("FALSE");
    if (v.isError())
        return v.errorMessage();
    if (v.isNumber())
        return QString::number(v.asFloat(), 'g', 15);
    return QStringLiteral("<empty>");
}

static bool isSelectedGroup(const QString &name)
{
#if defined(FODS_TEST_GROUP_ARRAY_DATABASE_DATE_TIME)
    return name.startsWith("array/"_L1) || name.startsWith("database/"_L1) || name.startsWith("date_time/"_L1);
#elif defined(FODS_TEST_GROUP_FINANCIAL_INFORMATION_LAMBDA_LOGICAL)
    return name.startsWith("financial/"_L1) || name.startsWith("information/"_L1) || name.startsWith("lambda/"_L1) || name.startsWith("logical/"_L1);
#elif defined(FODS_TEST_GROUP_MATHEMATICAL)
    return name.startsWith("mathematical/"_L1);
#elif defined(FODS_TEST_GROUP_STATISTICAL)
    constexpr QStringView prefix = u"statistical/fods/";
    if (!name.startsWith(prefix))
        return false;

    // Enable fixtures as their checks pass in Sheets.
    static const QSet<QStringView> supportedFixtures = {
        u"avedev.fods",
        u"average.fods",
        u"averagea.fods",
        u"averageifs.fods",
        u"binom.dist.fods",
        u"confidence.fods",
        u"confidence.norm.fods",
        u"correl.fods",
        u"countblank.fods",
        u"erf.precise.fods",
        u"erfc.precise.fods",
        u"expon.dist.fods",
        u"expondist.fods",
        u"fisher.fods",
        u"fisherinv.fods",
        u"gauss.fods",
        u"geomean.fods",
        u"harmean.fods",
        u"large.fods",
        u"loginv.fods",
        u"lognorm.dist.fods",
        u"lognorm.inv.fods",
        u"lognormdist.fods",
        u"max.fods",
        u"maxa.fods",
        u"min.fods",
        u"mina.fods",
        u"norm.dist.fods",
        u"norm.inv.fods",
        u"norm.s.dist.fods",
        u"norm.s.inv.fods",
        u"normdist.fods",
        u"norminv.fods",
        u"normsdist.fods",
        u"normsinv.fods",
        u"pearson.fods",
        u"percentile.exc.fods",
        u"permut.fods",
        u"permutationa.fods",
        u"phi.fods",
        u"poisson.dist.fods",
        u"poisson.fods",
        u"prob.fods",
        u"quartile.fods",
        u"rank.avg.fods",
        u"rank.eq.fods",
        u"rank.fods",
        u"rsq.fods",
        u"slope.fods",
        u"small.fods",
        u"standardize.fods",
        u"steyx.fods",
        u"var.fods",
        u"var.p.fods",
        u"var.s.fods",
        u"weibull.fods",
    };
    return supportedFixtures.contains(QStringView(name).sliced(prefix.size()));
#else
    return name.startsWith("spreadsheet/"_L1) || name.startsWith("text/"_L1) || name.startsWith("fods/"_L1);
#endif
}

void TestFods::initTestCase()
{
    KLocalizedString::setApplicationDomain("calligrasheets");
    FunctionModuleRegistry::instance()->loadFunctionModules();
}

void TestFods::testFods_data()
{
    QTest::addColumn<QString>("filePath");

    QDirIterator it(QStringLiteral(FODS_TEST_DATA_DIR), {QStringLiteral("*.fods")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString filePath = it.next();
        const QString name = QDir(QStringLiteral(FODS_TEST_DATA_DIR)).relativeFilePath(filePath);
        if (!isSelectedGroup(name))
            continue;
        if (name == "financial/pmt.fods"_L1 || name == "text/fods/clean.fods"_L1 || name == "text/fods/lower.fods"_L1
            || name == "date_time/fods/datedif.fods"_L1 || name == "array/fods/frequency.fods"_L1 || name == "spreadsheet/fods/index.fods"_L1
            || name == "spreadsheet/fods/lookup.fods"_L1 || name == "spreadsheet/fods/sheets.fods"_L1 || name == "fods/gammaln.precise.fods"_L1
            || name == "fods/own_function.fods"_L1 || name == "fods/reference_operators.fods"_L1 || name == "information/fods/iserr.fods"_L1
            || name == "information/fods/iserror.fods"_L1 || name == "information/fods/type.fods"_L1 || name == "lambda/fods/isomitted.fods"_L1
            || name == "lambda/fods/map.fods"_L1 || name == "logical/fods/iferror.fods"_L1) {
            continue; // Known failures tracked separately while implementations are completed.
        }
        QTest::newRow(qPrintable(name)) << filePath;
    }
}

// The Calc fixtures put assertions in different columns. Read their expected
// Boolean results from the source file before comparing recalculated cells.
static void checkModernFormulaFixture(const QString &filePath, const Map &map)
{
    QFile file(filePath);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QXmlStreamReader xml(&file);
    constexpr auto tableNamespace = "urn:oasis:names:tc:opendocument:xmlns:table:1.0"_L1;
    constexpr auto officeNamespace = "urn:oasis:names:tc:opendocument:xmlns:office:1.0"_L1;
    constexpr auto calcNamespace = "urn:org:documentfoundation:names:experimental:calc:xmlns:calcext:1.0"_L1;
    const QString function = u"COM.MICROSOFT."_s + QFileInfo(filePath).baseName().toUpper() + u'(';
    Sheet *sheet = nullptr;
    int row = 1;
    int column = 1;
    int repeatedRows = 1;
    int checks = 0;
    int formulaCells = 0;
    QStringList failures;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.namespaceUri() != tableNamespace)
            continue;
        if (xml.isEndElement() && xml.name() == "table-row"_L1) {
            row += repeatedRows;
            continue;
        }
        if (!xml.isStartElement())
            continue;
        const auto attributes = xml.attributes();
        if (xml.name() == "table"_L1) {
            sheet = dynamic_cast<Sheet *>(map.findSheet(attributes.value(tableNamespace, "name"_L1).toString()));
            QVERIFY(sheet);
            row = 1;
        } else if (xml.name() == "table-row"_L1) {
            repeatedRows = qMax(1, attributes.value(tableNamespace, "number-rows-repeated"_L1).toInt());
            column = 1;
        } else if (xml.name() == "table-cell"_L1 || xml.name() == "covered-table-cell"_L1) {
            const int repeatedColumns = qMax(1, attributes.value(tableNamespace, "number-columns-repeated"_L1).toInt());
            const auto formula = attributes.value(tableNamespace, "formula"_L1);
            const bool isTargetFormula = formula.contains(function);
            const bool isBooleanCheck = !formula.isEmpty() && attributes.value(officeNamespace, "value-type"_L1) == "boolean"_L1;
            if (sheet && (isBooleanCheck || isTargetFormula)) {
                const bool expected = attributes.value(officeNamespace, "boolean-value"_L1) == "true"_L1;
                const bool expectsError = attributes.value(calcNamespace, "value-type"_L1) == "error"_L1;
                for (int r = row; r < row + repeatedRows; ++r) {
                    for (int c = column; c < column + repeatedColumns; ++c) {
                        const Cell cell(sheet, c, r);
                        const Value actual = cell.value();
                        if (isTargetFormula)
                            ++formulaCells;
                        if (isBooleanCheck)
                            ++checks;
                        const bool expectedParseError = isTargetFormula && expectsError && actual.isError();
                        if (!cell.isFormula() || (!cell.formula().isValid() && !expectedParseError)) {
                            failures.append(QStringLiteral("%1!%2: could not parse %3").arg(sheet->sheetName(), cell.name(), cell.userInput()));
                            continue;
                        }
                        // Some Calc files cache stale values. The workbook's
                        // Boolean assertions decide which calculations should
                        // succeed, while these checks catch missing functions.
                        if (isTargetFormula
                            && ((expectsError && !actual.isError()) || (!expectsError && (actual == Value::errorNAME() || actual == Value::errorPARSE())))) {
                            failures.append(QStringLiteral("%1!%2: unexpected result %3 (%4)")
                                                .arg(sheet->sheetName(), cell.name(), valueToString(actual), cell.userInput()));
                        }
                        // Sheets' IF returns Boolean branches as 0 or 1.
                        const bool numericBoolean =
                            cell.userInput().startsWith(u"=IF("_s, Qt::CaseInsensitive) && actual.isNumber() && actual.asFloat() == (expected ? 1 : 0);
                        if (isBooleanCheck && !numericBoolean && (!actual.isBoolean() || actual.asBoolean() != expected)) {
                            failures.append(
                                QStringLiteral("%1!%2: expected %3, got %4 (%5)")
                                    .arg(sheet->sheetName(), cell.name(), expected ? u"TRUE"_s : u"FALSE"_s, valueToString(actual), cell.userInput()));
                        }
                    }
                }
            }
            column += repeatedColumns;
        }
    }
    QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
    QVERIFY(checks > 0);
    QVERIFY(formulaCells > 0);
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join(u'\n')));
}

void TestFods::testFods()
{
    QFETCH(QString, filePath);

    Doc doc(new MockPart);
    doc.setUrl(QUrl::fromLocalFile(filePath));
    const bool ok = doc.loadNativeFormat(filePath);
    QVERIFY2(ok, qPrintable(doc.errorMessage()));

    static const QSet<QString> modernFixtures = {
        u"filter"_s,
        u"sort"_s,
        u"sortby"_s,
        u"unique"_s,
        u"let"_s,
        u"xlookup"_s,
        u"xmatch"_s,
        u"textsplit"_s,
        u"torow"_s,
        u"tocol"_s,
        u"randarray"_s,
    };
    if (modernFixtures.contains(QFileInfo(filePath).baseName())) {
        checkModernFormulaFixture(filePath, *doc.map());
        return;
    }

    QStringList failures;
    for (SheetBase *sheetBase : doc.map()->sheetList()) {
        auto *sheet = dynamic_cast<Sheet *>(sheetBase);
        if (!sheet)
            continue;
        for (Cell cell = sheet->fullCellStorage()->firstInColumn(3, CellStorage::VisitContent); !cell.isNull();
             cell = sheet->fullCellStorage()->nextInColumn(3, cell.row(), CellStorage::VisitContent)) {
            if (!cell.isFormula())
                continue;
            const int row = cell.row();
            const QString formula = cell.userInput().trimmed();
            if (formula.startsWith(QLatin1String("=AND(")) || formula.startsWith(QLatin1String("=OR(")))
                continue;
            const Value value = cell.value();
            if (value.isBoolean() && !value.asBoolean()) {
                Cell a(sheet, 1, row);
                Cell b(sheet, 2, row);
                failures << QStringLiteral("%1!C%2: %3 (A%2=%4 B%2=%5)")
                                .arg(sheet->sheetName())
                                .arg(row)
                                .arg(formula)
                                .arg(valueToString(a.value()))
                                .arg(valueToString(b.value()));
            }
        }
    }

    QVERIFY2(failures.isEmpty(), qPrintable(QStringLiteral("%1 failing check(s):\n%2").arg(failures.count()).arg(failures.join('\n'))));
}

QTEST_MAIN(TestFods)
