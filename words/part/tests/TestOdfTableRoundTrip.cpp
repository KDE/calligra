// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TestOdfTableRoundTrip.h"

#include "MockPart.h"
#include "frames/KWTextFrameSet.h"
#include <KWCanvasItem.h>
#include <KWDocument.h>

#include <KoStore.h>
#include <KoStyleManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableStyle.h>
#include <KoTextDocument.h>
#include <KoTextEditor.h>
#include <KoTextTableTemplate.h>

#include <QDomDocument>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

using namespace Qt::StringLiterals;

namespace
{
const QString tableNs = QStringLiteral("urn:oasis:names:tc:opendocument:xmlns:table:1.0");
const QString textNs = QStringLiteral("urn:oasis:names:tc:opendocument:xmlns:text:1.0");
const QString styleNs = QStringLiteral("urn:oasis:names:tc:opendocument:xmlns:style:1.0");
const QString officeNs = QStringLiteral("urn:oasis:names:tc:opendocument:xmlns:office:1.0");
const QString xlinkNs = QStringLiteral("http://www.w3.org/1999/xlink");

// Columns 0-1 form a hidden group; row 0 is a header; rows 1-2 are a repeated row in a group.
const char content[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<office:document-content xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0"
    xmlns:style="urn:oasis:names:tc:opendocument:xmlns:style:1.0"
    xmlns:text="urn:oasis:names:tc:opendocument:xmlns:text:1.0"
    xmlns:table="urn:oasis:names:tc:opendocument:xmlns:table:1.0"
    xmlns:fo="urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"
    xmlns:xlink="http://www.w3.org/1999/xlink" office:version="1.3">
 <office:automatic-styles>
  <style:style style:name="T1" style:family="table">
   <style:table-properties style:width="16cm" table:align="margins" style:may-break-between-rows="false"/>
  </style:style>
  <style:style style:name="Unlocked" style:family="table-cell">
   <style:table-cell-properties style:cell-protect="none"/>
  </style:style>
 </office:automatic-styles>
 <office:body>
  <office:text>
   <table:table table:name="Data" table:style-name="T1" table:protected="true">
    <table:table-source xlink:type="simple" xlink:href="source.ods" table:table-name="Sheet1"/>
    <table:table-column-group table:display="false">
     <table:table-column table:number-columns-repeated="2"/>
    </table:table-column-group>
    <table:table-column/>
    <table:table-header-rows>
     <table:table-row>
      <table:table-cell table:number-columns-spanned="2"><text:p>Head</text:p></table:table-cell>
      <table:covered-table-cell><text:p>Covered</text:p></table:covered-table-cell>
      <table:table-cell><text:p>H3</text:p></table:table-cell>
     </table:table-row>
    </table:table-header-rows>
    <table:table-row-group>
     <table:table-row table:number-rows-repeated="2">
      <table:table-cell office:value-type="float" office:value="2" table:formula="of:=1+1"><text:p>2</text:p></table:table-cell>
      <table:table-cell table:style-name="Unlocked" table:number-columns-repeated="2"><text:p>R</text:p></table:table-cell>
     </table:table-row>
    </table:table-row-group>
    <text:soft-page-break/>
    <table:table-row>
     <table:table-cell table:protected="true"><text:p>P</text:p></table:table-cell>
     <table:table-cell><text:p>Q</text:p></table:table-cell>
     <table:table-cell>
      <table:table table:is-sub-table="true">
       <table:table-column table:number-columns-repeated="2"/>
       <table:table-row><table:table-cell><text:p>S1</text:p></table:table-cell><table:table-cell><text:p>S2</text:p></table:table-cell></table:table-row>
      </table:table>
     </table:table-cell>
    </table:table-row>
   </table:table>
  </office:text>
 </office:body>
</office:document-content>
)";

const char styles[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<office:document-styles xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0" office:version="1.3"/>
)";

const char manifest[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<manifest:manifest xmlns:manifest="urn:oasis:names:tc:opendocument:xmlns:manifest:1.0" manifest:version="1.3">
 <manifest:file-entry manifest:full-path="/" manifest:media-type="application/vnd.oasis.opendocument.text"/>
 <manifest:file-entry manifest:full-path="content.xml" manifest:media-type="text/xml"/>
 <manifest:file-entry manifest:full-path="styles.xml" manifest:media-type="text/xml"/>
</manifest:manifest>
)";

const char templateContent[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<office:document-content xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0"
    xmlns:style="urn:oasis:names:tc:opendocument:xmlns:style:1.0"
    xmlns:text="urn:oasis:names:tc:opendocument:xmlns:text:1.0"
    xmlns:table="urn:oasis:names:tc:opendocument:xmlns:table:1.0"
    xmlns:fo="urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0" office:version="1.3">
 <office:automatic-styles>
  <style:style style:name="Plain" style:family="table-cell">
   <style:table-cell-properties fo:padding="5pt"/>
  </style:style>
 </office:automatic-styles>
 <office:body>
  <office:text>
   <table:table table:name="Styled" table:template-name="Banded" table:use-first-row-styles="true" table:use-banding-rows-styles="true">
    <table:table-column table:number-columns-repeated="2"/>
    <table:table-row>
     <table:table-cell table:style-name="Plain"><text:p>A</text:p></table:table-cell>
     <table:table-cell table:style-name="Plain"><text:p>B</text:p></table:table-cell>
    </table:table-row>
    <table:table-row>
     <table:table-cell table:style-name="Plain"><text:p>1</text:p></table:table-cell>
     <table:table-cell table:style-name="Plain"><text:p>2</text:p></table:table-cell>
    </table:table-row>
   </table:table>
  </office:text>
 </office:body>
</office:document-content>
)";

const char templateStyles[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<office:document-styles xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0"
    xmlns:style="urn:oasis:names:tc:opendocument:xmlns:style:1.0"
    xmlns:table="urn:oasis:names:tc:opendocument:xmlns:table:1.0"
    xmlns:fo="urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0" office:version="1.3">
 <office:styles>
  <style:style style:name="Header" style:display-name="Banded Header" style:family="table-cell">
   <style:table-cell-properties fo:background-color="#b4c7e7" fo:border-bottom="1.5pt solid #2f5597"/>
   <style:text-properties fo:color="#ffffff" fo:font-weight="bold"/>
  </style:style>
  <style:style style:name="Body" style:family="table-cell">
   <style:table-cell-properties fo:border-bottom="0.5pt solid #2f5597"/>
  </style:style>
  <table:table-template table:name="Banded">
   <table:body table:style-name="Body"/>
   <table:first-row table:style-name="Header"/>
  </table:table-template>
 </office:styles>
</office:document-styles>
)";

bool writeOdt(const QString &path, const char *contentXml = content, const char *stylesXml = styles)
{
    std::unique_ptr<KoStore> store(KoStore::createStore(path, KoStore::Write, "application/vnd.oasis.opendocument.text", KoStore::Zip));
    for (const auto &[name, data] : {std::pair{"content.xml", contentXml}, {"styles.xml", stylesXml}, {"META-INF/manifest.xml", manifest}}) {
        if (!store->open(QString::fromLatin1(name)) || store->write(data, qstrlen(data)) != qint64(qstrlen(data)) || !store->close()) {
            return false;
        }
    }
    return store->finalize();
}

QDomDocument readContent(const QString &path, const QString &file = u"content.xml"_s)
{
    std::unique_ptr<KoStore> store(KoStore::createStore(path, KoStore::Read));
    QDomDocument xml;
    if (store && store->open(file)) {
        xml.setContent(store->read(store->size()), QDomDocument::ParseOption::UseNamespaceProcessing);
        store->close();
    }
    return xml;
}

// Saving renders a thumbnail, which needs a canvas item.
class Part : public MockPart
{
protected:
    QGraphicsItem *createCanvasItem(KoDocument *document) override
    {
        return new KWCanvasItem(QString(), qobject_cast<KWDocument *>(document));
    }
};

QList<QDomElement> childElements(const QDomElement &parent, const QString &ns = {}, const QString &name = {})
{
    QList<QDomElement> result;
    for (auto child = parent.firstChildElement(); !child.isNull(); child = child.nextSiblingElement()) {
        if (name.isEmpty() || (child.namespaceURI() == ns && child.localName() == name)) {
            result.append(child);
        }
    }
    return result;
}

int repeated(const QDomElement &element, const QString &attribute)
{
    return qMax(1, element.attributeNS(tableNs, attribute, QStringLiteral("1")).toInt());
}

// Rows directly in @p parent, counting repetitions.
int rowCount(const QDomElement &parent)
{
    int count = 0;
    for (const auto &row : childElements(parent, tableNs, QStringLiteral("table-row"))) {
        count += repeated(row, QStringLiteral("number-rows-repeated"));
    }
    return count;
}

// Cells of a row, expanded so each list entry is one grid position.
QList<QDomElement> cells(const QDomElement &row)
{
    QList<QDomElement> result;
    for (const auto &cell : childElements(row)) {
        if (cell.namespaceURI() == tableNs && (cell.localName() == QLatin1String("table-cell") || cell.localName() == QLatin1String("covered-table-cell"))) {
            for (int i = 0; i < repeated(cell, QStringLiteral("number-columns-repeated")); ++i) {
                result.append(cell);
            }
        }
    }
    return result;
}

QString cellStyleProperty(QDomDocument xml, const QString &styleName, const QString &property)
{
    const auto styles = xml.elementsByTagNameNS(styleNs, QStringLiteral("style"));
    for (int i = 0; i < styles.size(); ++i) {
        const auto style = styles.at(i).toElement();
        if (style.attributeNS(styleNs, QStringLiteral("name")) == styleName) {
            return style.firstChildElement().attributeNS(styleNs, property);
        }
    }
    return {};
}
}

void TestOdfTableRoundTrip::testTableRoundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString input = dir.filePath(QStringLiteral("input.odt"));
    const QString output = dir.filePath(QStringLiteral("output.odt"));
    QVERIFY(writeOdt(input));

    Part part;
    KWDocument doc(&part);
    QVERIFY(doc.loadNativeFormat(input));

    // The model.
    QTextCursor cursor(doc.mainFrameSet()->document());
    while (!cursor.currentTable() && cursor.movePosition(QTextCursor::NextBlock)) { }
    QTextTable *table = cursor.currentTable();
    QVERIFY(table);
    QCOMPARE(table->rows(), 4);
    QCOMPARE(table->columns(), 3);
    QCOMPARE(table->format().intProperty(KoTableStyle::NumberHeadingRows), 1);
    QCOMPARE(table->cellAt(0, 0).columnSpan(), 2);
    QVERIFY(KoTableColumnAndRowStyleManager::isProtected(table));
    QVERIFY(KoTableColumnAndRowStyleManager::isProtected(table, table->cellAt(1, 0)));
    QVERIFY(!KoTableColumnAndRowStyleManager::isProtected(table, table->cellAt(2, 2)));
    QVERIFY(KoTableColumnAndRowStyleManager::isProtected(table, table->cellAt(3, 0)));
    QVERIFY(KoTableColumnAndRowStyleManager::subTable(table->cellAt(3, 2)));

    doc.setOutputMimeType("application/vnd.oasis.opendocument.text");
    QVERIFY(doc.saveNativeFormat(output));
    QDomDocument xml = readContent(output);
    const auto tables = xml.elementsByTagNameNS(tableNs, QStringLiteral("table"));
    QCOMPARE(tables.size(), 2);
    const QDomElement saved = tables.at(0).toElement();
    QCOMPARE(saved.attributeNS(tableNs, QStringLiteral("name")), QStringLiteral("Data"));
    QCOMPARE(saved.attributeNS(tableNs, QStringLiteral("protected")), QStringLiteral("true"));
    QCOMPARE(cellStyleProperty(xml, saved.attributeNS(tableNs, QStringLiteral("style-name")), QStringLiteral("may-break-between-rows")),
             QStringLiteral("false"));

    const auto source = childElements(saved, tableNs, QStringLiteral("table-source"));
    QCOMPARE(source.size(), 1);
    QCOMPARE(source.first().attributeNS(xlinkNs, QStringLiteral("href")), QStringLiteral("source.ods"));

    // Columns: a hidden group of two, then one.
    const auto columnGroups = childElements(saved, tableNs, QStringLiteral("table-column-group"));
    QCOMPARE(columnGroups.size(), 1);
    QCOMPARE(columnGroups.first().attributeNS(tableNs, QStringLiteral("display")), QStringLiteral("false"));
    int groupColumns = 0;
    for (const auto &column : childElements(columnGroups.first(), tableNs, QStringLiteral("table-column"))) {
        groupColumns += repeated(column, QStringLiteral("number-columns-repeated"));
    }
    QCOMPARE(groupColumns, 2);
    QCOMPARE(childElements(saved, tableNs, QStringLiteral("table-column")).size(), 1);

    // Rows: header, a group of two, a soft page break, then the last row.
    QStringList order;
    for (const auto &child : childElements(saved)) {
        if (child.localName() != QLatin1String("table-column") && child.localName() != QLatin1String("table-column-group")
            && child.localName() != QLatin1String("table-source")) {
            order.append(child.localName());
        }
    }
    QCOMPARE(
        order,
        (QStringList{QStringLiteral("table-header-rows"), QStringLiteral("table-row-group"), QStringLiteral("soft-page-break"), QStringLiteral("table-row")}));
    const auto header = childElements(saved, tableNs, QStringLiteral("table-header-rows")).first();
    const auto group = childElements(saved, tableNs, QStringLiteral("table-row-group")).first();
    QCOMPARE(rowCount(header), 1);
    QCOMPARE(rowCount(group), 2);

    // The merged header cell keeps the covered cell's content.
    const auto headerCells = cells(childElements(header, tableNs, QStringLiteral("table-row")).first());
    QCOMPARE(headerCells.size(), 3);
    QCOMPARE(headerCells[0].attributeNS(tableNs, QStringLiteral("number-columns-spanned")), QStringLiteral("2"));
    QCOMPARE(headerCells[1].localName(), QStringLiteral("covered-table-cell"));
    QCOMPARE(headerCells[1].text(), QStringLiteral("Covered"));

    // Typed values, formulas and cell protection.
    const auto groupCells = cells(childElements(group, tableNs, QStringLiteral("table-row")).first());
    QCOMPARE(groupCells.size(), 3);
    QCOMPARE(groupCells[0].attributeNS(tableNs, QStringLiteral("formula")), QStringLiteral("of:=1+1"));
    QCOMPARE(groupCells[0].attributeNS(officeNs, QStringLiteral("value-type")), QStringLiteral("float"));
    QCOMPARE(groupCells[0].attributeNS(officeNs, QStringLiteral("value")), QStringLiteral("2"));
    QCOMPARE(cellStyleProperty(xml, groupCells[1].attributeNS(tableNs, QStringLiteral("style-name")), QStringLiteral("cell-protect")), QStringLiteral("none"));

    const auto lastCells = cells(childElements(saved, tableNs, QStringLiteral("table-row")).first());
    QCOMPARE(lastCells.size(), 3);
    QCOMPARE(lastCells[0].attributeNS(tableNs, QStringLiteral("protected")), QStringLiteral("true"));
    const auto subTable = childElements(lastCells[2], tableNs, QStringLiteral("table"));
    QCOMPARE(subTable.size(), 1);
    QCOMPARE(subTable.first().attributeNS(tableNs, QStringLiteral("is-sub-table")), QStringLiteral("true"));
    QCOMPARE(cells(childElements(subTable.first(), tableNs, QStringLiteral("table-row")).first()).size(), 2);
}

void TestOdfTableRoundTrip::testTableTemplateRoundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString input = dir.filePath(u"input.odt"_s);
    const QString output = dir.filePath(u"output.odt"_s);
    QVERIFY(writeOdt(input, templateContent, templateStyles));

    Part part;
    KWDocument doc(&part);
    QVERIFY(doc.loadNativeFormat(input));
    QTextCursor cursor(doc.mainFrameSet()->document());
    while (!cursor.currentTable() && cursor.movePosition(QTextCursor::NextBlock)) { }
    QTextTable *table = cursor.currentTable();
    QVERIFY(table);
    KoStyleManager *styleManager = KoTextDocument(doc.mainFrameSet()->document()).styleManager();
    const KoTextTableTemplate *tableTemplate = styleManager->tableTemplate(table->format().intProperty(KoTableStyle::TableTemplate));
    QVERIFY(tableTemplate);
    QCOMPARE(tableTemplate->name(), u"Banded"_s);
    QVERIFY(table->format().boolProperty(KoTableStyle::UseFirstRowStyles));
    QVERIFY(table->format().boolProperty(KoTableStyle::UseBandingRowStyles));
    // A cell style without borders leaves them to the template.
    QVERIFY(!table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::Borders));

    doc.setOutputMimeType("application/vnd.oasis.opendocument.text");
    QVERIFY(doc.saveNativeFormat(output));
    const QDomElement saved = readContent(output).elementsByTagNameNS(tableNs, u"table"_s).at(0).toElement();
    QCOMPARE(saved.attributeNS(tableNs, u"template-name"_s), u"Banded"_s);
    QCOMPARE(saved.attributeNS(tableNs, u"use-first-row-styles"_s), u"true"_s);
    QCOMPARE(saved.attributeNS(tableNs, u"use-banding-rows-styles"_s), u"true"_s);

    QDomDocument stylesXml = readContent(output, u"styles.xml"_s);
    const auto templates = stylesXml.elementsByTagNameNS(tableNs, u"table-template"_s);
    QCOMPARE(templates.size(), 1);
    const QDomElement savedTemplate = templates.at(0).toElement();
    QCOMPARE(savedTemplate.attributeNS(tableNs, u"name"_s), u"Banded"_s);
    // Only the parts the template uses.
    QCOMPARE(childElements(savedTemplate).size(), 2);
    const QString headerStyle = childElements(savedTemplate, tableNs, u"first-row"_s).value(0).attributeNS(tableNs, u"style-name"_s);
    QVERIFY(!headerStyle.isEmpty());
    const auto cellStyles = stylesXml.elementsByTagNameNS(styleNs, u"style"_s);
    QString headerBackground;
    for (int i = 0; i < cellStyles.size(); ++i) {
        const QDomElement style = cellStyles.at(i).toElement();
        if (style.attributeNS(styleNs, u"name"_s) == headerStyle) {
            headerBackground = style.firstChildElement().attributeNS(u"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"_s, u"background-color"_s);
        }
    }
    QCOMPARE(headerBackground, u"#b4c7e7"_s);
}

void TestOdfTableRoundTrip::testTableTemplateWrittenOut()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString input = dir.filePath(u"input.odt"_s);
    const QString output = dir.filePath(u"output.odt"_s);
    QVERIFY(writeOdt(input, templateContent, templateStyles));
    {
        Part part;
        KWDocument doc(&part);
        QVERIFY(doc.loadNativeFormat(input));
        doc.setOutputMimeType("application/vnd.oasis.opendocument.text");
        QVERIFY(doc.saveNativeFormat(output));
    }

    // Readers that don't apply templates get the look in the cell and paragraph styles.
    const QString foNs = u"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"_s;
    QDomDocument content = readContent(output);
    const auto styles = content.elementsByTagNameNS(styleNs, u"style"_s);
    const auto properties = [&](const QString &name, const QString &kind) {
        for (int i = 0; i < styles.size(); ++i) {
            const QDomElement style = styles.at(i).toElement();
            if (style.attributeNS(styleNs, u"name"_s) == name) {
                return style.firstChildElement(kind, styleNs);
            }
        }
        return QDomElement();
    };
    const auto cells = content.elementsByTagNameNS(tableNs, u"table-cell"_s);
    QCOMPARE(cells.size(), 4);
    const QDomElement header = cells.at(0).toElement();
    const QDomElement body = cells.at(2).toElement();
    const QDomElement headerCell = properties(header.attributeNS(tableNs, u"style-name"_s), u"table-cell-properties"_s);
    QCOMPARE(headerCell.attributeNS(foNs, u"background-color"_s), u"#b4c7e7"_s);
    QVERIFY(headerCell.attributeNS(foNs, u"border-bottom"_s).contains(u"#2f5597"_s));
    QVERIFY(!properties(body.attributeNS(tableNs, u"style-name"_s), u"table-cell-properties"_s).hasAttributeNS(foNs, u"background-color"_s));
    const QString paragraphStyle = header.firstChildElement(u"p"_s, textNs).attributeNS(textNs, u"style-name"_s);
    const QDomElement headerText = properties(paragraphStyle, u"text-properties"_s);
    QCOMPARE(headerText.attributeNS(foNs, u"color"_s), u"#ffffff"_s);
    QCOMPARE(headerText.attributeNS(foNs, u"font-weight"_s), u"bold"_s);

    // The template's cell style keeps its name.
    QDomDocument stylesXml = readContent(output, u"styles.xml"_s);
    const auto namedStyles = stylesXml.elementsByTagNameNS(styleNs, u"style"_s);
    QStringList displayNames;
    for (int i = 0; i < namedStyles.size(); ++i) {
        displayNames << namedStyles.at(i).toElement().attributeNS(styleNs, u"display-name"_s);
    }
    QVERIFY(displayNames.contains(u"Banded Header"_s));

    // Reopened, the written-out text formatting follows a change of template.
    Part part;
    KWDocument doc(&part);
    QVERIFY(doc.loadNativeFormat(output));
    QTextDocument *document = doc.mainFrameSet()->document();
    QTextCursor cursor(document);
    while (!cursor.currentTable() && cursor.movePosition(QTextCursor::NextBlock)) { }
    QTextTable *table = cursor.currentTable();
    QVERIFY(table);
    const QTextBlock headerBlock = table->cellAt(0, 0).firstCursorPosition().block();
    QCOMPARE(headerBlock.begin().fragment().charFormat().foreground().color(), QColor(Qt::white));
    KoTextEditor *editor = KoTextDocument(document).textEditor();
    editor->setPosition(headerBlock.position());
    editor->setTableTemplate(0);
    const QTextCharFormat format = table->cellAt(0, 0).firstCursorPosition().block().begin().fragment().charFormat();
    QVERIFY(!format.hasProperty(QTextFormat::ForegroundBrush));
    QVERIFY(!format.hasProperty(QTextFormat::FontWeight));
}

QTEST_MAIN(TestOdfTableRoundTrip)
