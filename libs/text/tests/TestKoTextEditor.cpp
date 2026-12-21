/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2011 Boudewijn Rempt <boud@kogmbh.com>
 * SPDX-FileCopyrightText: 2014-2015 Denis Kuplyakov <dener.kup@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#include "TestKoTextEditor.h"

#include <QList>
#include <QMetaType>
#include <QStack>
#include <QString>
#include <QTest>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QTextTable>
#include <QUuid>

#include <memory>

#include <KoBookmark.h>
#include <KoDocumentResourceManager.h>
#include <KoInlineTextObjectManager.h>
#include <KoParagraphStyle.h>
#include <KoSection.h>
#include <KoSectionEnd.h>
#include <KoSectionModel.h>
#include <KoSectionUtils.h>
#include <KoShape.h>
#include <KoShapeBasedDocumentBase.h>
#include <KoShapeController.h>
#include <KoStyleManager.h>
#include <KoTableCellStyle.h>
#include <KoTableColumnAndRowStyleManager.h>
#include <KoTableColumnStyle.h>
#include <KoTableRowStyle.h>
#include <KoTableStyle.h>
#include <KoTextDocument.h>
#include <KoTextEditor.h>
#include <KoTextRangeManager.h>
#include <KoTextTableTemplate.h>
#include <kundo2stack.h>

#include "TextDebug.h"

using namespace Qt::StringLiterals;
/**
 * Convenient class to create a document and assign
 * stuff like KoTextRangeManager, etc. automatically.
 */
class TestDocument : public KoShapeBasedDocumentBase
{
public:
    TestDocument()
    {
        m_document = new QTextDocument();

        KoTextDocument textDoc(m_document);
        auto editor = new KoTextEditor(m_document);
        auto undoStack = new KUndo2Stack(m_document);
        textDoc.setUndoStack(undoStack);

        textDoc.setInlineTextObjectManager(&m_inlineObjectManager);
        textDoc.setTextRangeManager(&m_rangeManager);
        textDoc.setStyleManager(new KoStyleManager(m_document));
        textDoc.setTextEditor(editor);
    }

    ~TestDocument() override
    {
        delete m_document;
    }

    void addShape(KoShape *shape) override
    {
        m_shapes << shape;
    }

    void removeShape(KoShape *shape) override
    {
        m_shapes.removeAll(shape);
    }

    KoTextEditor *textEditor()
    {
        return KoTextDocument(m_document).textEditor();
    }

    KoSectionModel *sectionModel()
    {
        return KoTextDocument(m_document).sectionModel();
    }

    QList<KoShape *> m_shapes;

    QTextDocument *m_document;
    KoInlineTextObjectManager m_inlineObjectManager;
    KoTextRangeManager m_rangeManager;
};

class TestEditorCommand final : public KUndo2Command
{
public:
    TestEditorCommand(int *redoCount, int *undoCount, int *destroyed)
        : m_redoCount(redoCount)
        , m_undoCount(undoCount)
        , m_destroyed(destroyed)
    {
    }

    ~TestEditorCommand() override
    {
        ++*m_destroyed;
    }

    void redo() override
    {
        ++*m_redoCount;
    }

    void undo() override
    {
        ++*m_undoCount;
    }

private:
    int *m_redoCount;
    int *m_undoCount;
    int *m_destroyed;
};

const QString lorem(
    "Lorem ipsum dolor sit amet, consectetur adipisicing elit, sed do eiusmod tempor"
    "incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud"
    "exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat.\n"
    "Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla"
    "pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia"
    "deserunt mollit anim id est laborum.\n");

/* FIXME: all the meaning part of this test was commented by boud in 2011
void TestKoTextEditor::testInsertInlineObject()
{
    QObject parent;

    // create a document
    QTextDocument doc;

    KoInlineTextObjectManager inlineObjectManager(&parent);
    KoTextDocument textDoc(&doc);
    textDoc.setInlineTextObjectManager(&inlineObjectManager);

    KoTextEditor editor(&doc);
    textDoc.setTextEditor(&editor);

    // Hmm, what kind of inline object should we test. variables maybe?
    // enter some lorem ipsum
    editor.insertText(lorem);
    KoBookmark *startmark = new KoBookmark(editor.document());
    startmark->setName("single!");
    editor.insertInlineObject(startmark);
    Q_ASSERT(startmark->id() == 1);
    Q_ASSERT(startmark->name() == "single!");
    Q_ASSERT(startmark->position() == 444);

    QTextCursor cursor = doc.find(QString(QChar::ObjectReplacementCharacter), 0);
    Q_ASSERT(cursor.position() == 444);

    KoInlineObject *obj = inlineObjectManager.inlineTextObject(cursor.charFormat());

    Q_ASSERT(obj == startmark);
} */

void TestKoTextEditor::testRemoveSelectedText()
{
    TestDocument doc;

    KoTextEditor *editor = doc.textEditor();
    KoTextRangeManager *rangeManager = &doc.m_rangeManager;

    // enter some lorem ipsum
    editor->insertText(lorem);

    QTextCursor cur(doc.m_document);
    cur.setPosition(editor->position());
    KoBookmark *bookmark = new KoBookmark(cur);
    bookmark->setName("start!");
    bookmark->setPositionOnlyMode(false); // we want it to be several chars long
    rangeManager->insert(bookmark);

    editor->insertText(lorem);

    bookmark->setRangeEnd(editor->position());

    QCOMPARE(bookmark->rangeStart(), lorem.length());
    QCOMPARE(bookmark->rangeEnd(), lorem.length() * 2);
    Q_ASSERT(rangeManager->textRanges().length() == 1);

    // select all text
    editor->setPosition(0, QTextCursor::MoveAnchor);
    editor->movePosition(QTextCursor::End, QTextCursor::KeepAnchor);

    Q_ASSERT(editor->hasSelection());

    // remove the text + the bookmark from the document
    editor->deleteChar();

    // check whether the bookmark has gone.
    Q_ASSERT(rangeManager->textRanges().length() == 0);

    // the manager keeps deleted ranges around for undo purposes; it doesn't own them.
    delete bookmark;
}

void TestKoTextEditor::testUniqueCommandOwnership()
{
    int redoCount = 0;
    int undoCount = 0;
    int destroyed = 0;
    {
        TestDocument doc;
        auto command = std::make_unique<TestEditorCommand>(&redoCount, &undoCount, &destroyed);
        doc.textEditor()->addCommand(std::move(command));

        KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
        QCOMPARE(undoStack->count(), 1);
        QCOMPARE(redoCount, 1);
        QVERIFY(!command);

        undoStack->undo();
        QCOMPARE(undoCount, 1);
        undoStack->redo();
        QCOMPARE(redoCount, 2);
    }
    QCOMPARE(destroyed, 1);
}

namespace
{
class TestInlineObject : public KoInlineObject
{
public:
    TestInlineObject()
        : KoInlineObject(false)
    {
    }
    void saveOdf(KoShapeSavingContext &) override
    {
    }
    bool loadOdf(const KoXmlElement &, KoShapeLoadingContext &) override
    {
        return false;
    }
    void updatePosition(const QTextDocument *, int, const QTextCharFormat &) override
    {
    }
    void resize(const QTextDocument *, QTextInlineObject &, int, const QTextCharFormat &, QPaintDevice *) override
    {
    }
    void paint(QPainter &, QPaintDevice *, const QTextDocument *, const QRectF &, const QTextInlineObject &, int, const QTextCharFormat &) override
    {
    }
};
}

void TestKoTextEditor::testInsertVariableUndo()
{
    TestDocument doc;
    // The document does not own inserted inline objects; drop it while its manager still exists.
    auto variable = std::make_unique<TestInlineObject>();
    auto *editor = doc.textEditor();
    editor->insertText(QStringLiteral("Page "));
    editor->insertInlineObject(variable.get());

    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    QCOMPARE(doc.m_document->toPlainText(), QStringLiteral("Page ") + QChar::ObjectReplacementCharacter);
    undoStack->undo();
    QCOMPARE(doc.m_document->toPlainText(), QStringLiteral("Page "));
    undoStack->redo();
    QCOMPARE(doc.m_document->toPlainText(), QStringLiteral("Page ") + QChar::ObjectReplacementCharacter);
}

void TestKoTextEditor::testTablePageFlowUndo()
{
    TestDocument doc;
    auto *editor = doc.textEditor();
    editor->insertTable(4, 2);
    auto *table = editor->currentTable();
    QVERIFY(table);
    editor->setPosition(table->cellAt(1, 0).firstPosition());

    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    const auto headingRows = [table] {
        return table->format().intProperty(KoTableStyle::NumberHeadingRows);
    };
    const auto keepsRowTogether = [table](int row) {
        return table->format().property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>().rowStyle(row).keepTogether();
    };

    editor->setTableHeadingRows(2);
    QCOMPARE(headingRows(), 2);
    using Range = KoTableColumnAndRowStyleManager::StructureRange;
    QCOMPARE(KoTableColumnAndRowStyleManager::structure(table, Qt::Vertical), (KoTableColumnAndRowStyleManager::Structure{{0, 2, Range::Header}}));
    editor->setTableHeadingRows(1);
    QCOMPARE(KoTableColumnAndRowStyleManager::structure(table, Qt::Vertical), (KoTableColumnAndRowStyleManager::Structure{{0, 1, Range::Header}}));
    undoStack->undo();
    QCOMPARE(headingRows(), 2);

    editor->setTableMayBreakBetweenRows(false);
    QVERIFY(!table->format().boolProperty(KoTableStyle::MayBreakBetweenRows));
    undoStack->undo();
    QVERIFY(!table->format().hasProperty(KoTableStyle::MayBreakBetweenRows));

    editor->setTableRowsKeepTogether(true);
    QVERIFY(keepsRowTogether(1));
    QVERIFY(!keepsRowTogether(0));
    undoStack->undo();
    QVERIFY(!keepsRowTogether(1));
    undoStack->redo();
    QVERIFY(keepsRowTogether(1));
}

void TestKoTextEditor::testSplitTableCell()
{
    TestDocument doc;
    auto *editor = doc.textEditor();
    editor->insertTable(2, 2);
    auto *table = editor->currentTable();
    QVERIFY(table);
    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    const auto relativeWidths = [table] {
        const auto manager = table->format().property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
        QList<qreal> widths;
        for (int column = 0; column < table->columns(); ++column) {
            const auto style = manager.columnStyle(column);
            widths.append(style.hasProperty(KoTableColumnStyle::RelativeColumnWidth) ? style.relativeColumnWidth() : -1);
        }
        return widths;
    };

    // A plain cell becomes two, and the rest of its column stays one cell per row.
    editor->setPosition(table->cellAt(0, 0).firstPosition());
    editor->splitTableCells();
    QCOMPARE(table->columns(), 3);
    QCOMPARE(table->cellAt(0, 0).columnSpan(), 1);
    QCOMPARE(table->cellAt(1, 0).columnSpan(), 2);
    QCOMPARE(relativeWidths(), (QList<qreal>{0.5, 0.5, 1}));
    undoStack->undo();
    QCOMPARE(table->columns(), 2);
    QCOMPARE(relativeWidths(), (QList<qreal>{-1, -1}));
    undoStack->redo();
    QCOMPARE(table->columns(), 3);
    QCOMPARE(table->cellAt(1, 0).columnSpan(), 2);
    QCOMPARE(relativeWidths(), (QList<qreal>{0.5, 0.5, 1}));

    // A merged cell is unmerged.
    editor->setPosition(table->cellAt(1, 0).firstPosition());
    editor->splitTableCells();
    QCOMPARE(table->columns(), 3);
    QCOMPARE(table->cellAt(1, 0).columnSpan(), 1);
    undoStack->undo();
    QCOMPARE(table->cellAt(1, 0).columnSpan(), 2);
}

void TestKoTextEditor::testTableProtection()
{
    TestDocument doc;
    auto *editor = doc.textEditor();
    editor->insertTable(2, 2);
    auto *table = editor->currentTable();
    QVERIFY(table);
    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    const auto typeIn = [&](int row, int column) {
        const QTextTableCell cell = table->cellAt(row, column);
        editor->setPosition(cell.firstPosition());
        editor->insertText(QStringLiteral("x"));
        return table->cellAt(row, column).lastPosition() > table->cellAt(row, column).firstPosition();
    };

    // A protected cell rejects text and keeps its row from being deleted.
    editor->setPosition(table->cellAt(0, 0).firstPosition());
    editor->setTableCellsProtected(true);
    QVERIFY(!typeIn(0, 0));
    QVERIFY(typeIn(0, 1));
    editor->deleteTableRow();
    QCOMPARE(table->rows(), 2);
    editor->setPosition(table->cellAt(0, 0).firstPosition());
    editor->setTableCellsProtected(false);
    QVERIFY(typeIn(0, 0));

    // A protected table locks its structure and, by default, its cells.
    QTextTableFormat format = table->format();
    format.setProperty(KoTableStyle::TableIsProtected, true);
    const_cast<QTextTable *>(table)->setFormat(format);
    QVERIFY(!typeIn(1, 0));
    editor->insertTableRowBelow();
    editor->mergeTableCells();
    editor->setTableHeadingRows(1);
    QCOMPARE(table->rows(), 2);
    QCOMPARE(table->format().intProperty(KoTableStyle::NumberHeadingRows), 0);

    // Unprotecting a cell in a protected table opts it out.
    editor->setPosition(table->cellAt(1, 0).firstPosition());
    editor->setTableCellsProtected(false);
    QVERIFY(typeIn(1, 0));
    undoStack->undo();
    undoStack->undo();
    QVERIFY(!typeIn(1, 0));
}

void TestKoTextEditor::testTableFormatting()
{
    TestDocument doc;
    auto *editor = doc.textEditor();
    editor->insertText(u"Before"_s);
    editor->insertTable(2, 3);
    auto *table = const_cast<QTextTable *>(editor->currentTable());
    QVERIFY(table);
    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    const auto manager = [table] {
        return table->format().property(KoTableStyle::ColumnAndRowStyleManager).value<KoTableColumnAndRowStyleManager>();
    };

    // Column width, and back to automatic.
    editor->setPosition(table->cellAt(0, 1).firstPosition());
    editor->setTableColumnWidth(50);
    QCOMPARE(manager().columnStyle(1).columnWidth(), 50.0);
    QVERIFY(!manager().columnStyle(0).hasProperty(KoTableColumnStyle::ColumnWidth));
    editor->setTableColumnWidth(0);
    QVERIFY(!manager().columnStyle(1).hasProperty(KoTableColumnStyle::ColumnWidth));
    undoStack->undo();
    QCOMPARE(manager().columnStyle(1).columnWidth(), 50.0);

    // Distributing replaces fixed widths with equal shares.
    editor->distributeTableColumns();
    for (int column = 0; column < 3; ++column) {
        QVERIFY(!manager().columnStyle(column).hasProperty(KoTableColumnStyle::ColumnWidth));
        QCOMPARE(manager().columnStyle(column).relativeColumnWidth(), 1.0);
    }
    undoStack->undo();
    QCOMPARE(manager().columnStyle(1).columnWidth(), 50.0);

    // Row height.
    editor->setTableRowHeight(30);
    QCOMPARE(manager().rowStyle(0).minimumRowHeight(), 30.0);
    undoStack->undo();
    QVERIFY(!manager().rowStyle(0).hasProperty(KoTableRowStyle::MinimumRowHeight));

    // Cell background, on the cell under the cursor only.
    editor->setTableCellBackground(Qt::yellow);
    QCOMPARE(table->cellAt(0, 1).format().property(KoTableCellStyle::CellBackgroundBrush).value<QBrush>().color(), QColor(Qt::yellow));
    QVERIFY(!table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::CellBackgroundBrush));
    editor->setTableCellBackground(Qt::transparent);
    QVERIFY(!table->cellAt(0, 1).format().hasProperty(KoTableCellStyle::CellBackgroundBrush));

    // Vertical alignment and padding, each one undo step.
    editor->setTableCellVerticalAlignment(Qt::AlignVCenter);
    QCOMPARE(KoTableCellStyle(table->cellAt(0, 1).format().toTableCellFormat()).alignment(), Qt::AlignVCenter);
    QCOMPARE(KoTableCellStyle(table->cellAt(0, 0).format().toTableCellFormat()).alignment(), Qt::AlignTop);
    editor->setTableCellPadding(12);
    const KoTableCellStyle padded(table->cellAt(0, 1).format().toTableCellFormat());
    QCOMPARE(padded.topPadding(), 12.0);
    QCOMPARE(padded.leftPadding(), 12.0);
    QCOMPARE(padded.rightPadding(), 12.0);
    QCOMPARE(padded.bottomPadding(), 12.0);
    undoStack->undo();
    QCOMPARE(KoTableCellStyle(table->cellAt(0, 1).format().toTableCellFormat()).topPadding(), 5.0);
    undoStack->undo();
    QCOMPARE(KoTableCellStyle(table->cellAt(0, 1).format().toTableCellFormat()).alignment(), Qt::AlignTop);

    // Table properties are blocked while the table is protected, but unprotecting works.
    editor->setTableProtected(true);
    QTextTableFormat format = table->format();
    format.setProperty(KoTableStyle::TableName, u"Renamed"_s);
    editor->setTableFormat(format);
    QVERIFY(!table->format().hasProperty(KoTableStyle::TableName));
    editor->deleteTable();
    QVERIFY(editor->currentTable());
    editor->setTableProtected(false);
    format = table->format();
    format.setProperty(KoTableStyle::TableName, u"Renamed"_s);
    editor->setTableFormat(format);
    QCOMPARE(table->format().stringProperty(KoTableStyle::TableName), u"Renamed"_s);

    // Deleting the table keeps the text around it.
    editor->setPosition(table->cellAt(1, 1).firstPosition());
    editor->deleteTable();
    QVERIFY(!editor->currentTable());
    QVERIFY(doc.m_document->rootFrame()->childFrames().isEmpty());
    QVERIFY(doc.m_document->toPlainText().startsWith("Before"_L1));
    undoStack->undo();
    QCOMPARE(doc.m_document->rootFrame()->childFrames().size(), 1);
}

void TestKoTextEditor::testTableCellNavigation()
{
    TestDocument doc;
    auto *editor = doc.textEditor();
    QVERIFY(!editor->moveToTableCell(true));
    editor->insertTable(2, 3);
    auto *table = const_cast<QTextTable *>(editor->currentTable());
    table->mergeCells(0, 1, 2, 1); // B1 spans two rows
    const auto cellAtCursor = [&] {
        const QTextTableCell cell = table->cellAt(editor->position());
        return QPoint(cell.column(), cell.row());
    };

    // Forward in reading order, skipping the covered cell under B1.
    const QList<QPoint> order = {{0, 0}, {1, 0}, {2, 0}, {0, 1}, {2, 1}};
    editor->setPosition(table->cellAt(0, 0).firstPosition());
    for (int i = 1; i < order.size(); ++i) {
        QVERIFY(editor->moveToTableCell(true));
        QCOMPARE(cellAtCursor(), order[i]);
    }
    for (int i = order.size() - 2; i >= 0; --i) {
        QVERIFY(editor->moveToTableCell(false));
        QCOMPARE(cellAtCursor(), order[i]);
    }
    // Backwards from the first cell stays put.
    QVERIFY(editor->moveToTableCell(false));
    QCOMPARE(cellAtCursor(), QPoint(0, 0));

    // Moving on from the last cell adds a row, undone in one step.
    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    editor->setPosition(table->cellAt(1, 2).firstPosition());
    QVERIFY(editor->moveToTableCell(true));
    QCOMPARE(table->rows(), 3);
    QCOMPARE(cellAtCursor(), QPoint(0, 2));
    QCOMPARE(table->cellAt(2, 1).rowSpan(), 1);
    undoStack->undo();
    QCOMPARE(table->rows(), 2);

    // A protected table gets no new rows.
    editor->setPosition(table->cellAt(1, 2).firstPosition());
    editor->setTableProtected(true);
    QVERIFY(editor->moveToTableCell(true));
    QCOMPARE(table->rows(), 2);
}

void TestKoTextEditor::testTableTemplate()
{
    TestDocument doc;
    auto *editor = doc.textEditor();
    KoStyleManager *styleManager = KoTextDocument(doc.m_document).styleManager();
    auto *header = new KoTableCellStyle;
    header->setBackground(Qt::blue);
    styleManager->add(header);
    auto *body = new KoTableCellStyle;
    styleManager->add(body);
    auto *band = new KoTableCellStyle;
    styleManager->add(band);
    auto *tableTemplate = new KoTextTableTemplate;
    tableTemplate->setName(u"Blue"_s);
    tableTemplate->setFirstRow(header->styleId());
    tableTemplate->setBody(body->styleId());
    tableTemplate->setEvenRows(band->styleId());
    styleManager->add(tableTemplate);
    QCOMPARE(styleManager->tableTemplates(), QList<KoTextTableTemplate *>{tableTemplate});

    // Only the enabled parts of the template are used, the header first.
    QTextTableFormat flags;
    QCOMPARE(tableTemplate->cellStyleId(flags, 0, 0, 4, 2), body->styleId());
    flags.setProperty(KoTableStyle::UseFirstRowStyles, true);
    flags.setProperty(KoTableStyle::UseBandingRowStyles, true);
    QCOMPARE(tableTemplate->cellStyleId(flags, 0, 0, 4, 2), header->styleId());
    QCOMPARE(tableTemplate->cellStyleId(flags, 1, 0, 4, 2), band->styleId());
    QCOMPARE(tableTemplate->cellStyleId(flags, 2, 0, 4, 2), body->styleId());

    editor->insertTable(3, 2);
    auto *table = const_cast<QTextTable *>(editor->currentTable());
    editor->setTableCellBackground(Qt::yellow);
    QVERIFY(table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::Borders));

    // Applying a template turns on the header and banded rows, and drops the cell borders and fill.
    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();
    editor->setTableTemplate(tableTemplate->styleId());
    QCOMPARE(table->format().intProperty(KoTableStyle::TableTemplate), tableTemplate->styleId());
    QVERIFY(table->format().boolProperty(KoTableStyle::UseFirstRowStyles));
    QVERIFY(table->format().boolProperty(KoTableStyle::UseBandingRowStyles));
    QVERIFY(!table->format().boolProperty(KoTableStyle::UseFirstColumnStyles));
    QVERIFY(!table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::Borders));
    QVERIFY(!table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::CellBackgroundBrush));
    QCOMPARE(KoTableCellStyle(table->cellAt(0, 0).format().toTableCellFormat()).topPadding(), 5.0);
    undoStack->undo();
    QVERIFY(!table->format().hasProperty(KoTableStyle::TableTemplate));
    QVERIFY(table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::CellBackgroundBrush));
    undoStack->redo();

    // Removing it brings plain borders back.
    editor->setTableTemplate(0);
    QVERIFY(!table->format().hasProperty(KoTableStyle::TableTemplate));
    QVERIFY(table->cellAt(0, 0).format().hasProperty(KoTableCellStyle::Borders));
    QVERIFY(KoTableCellStyle(table->cellAt(0, 0).format().toTableCellFormat()).hasBorders());
}

void TestKoTextEditor::testSkipParagraphHiddenByTable()
{
    const auto hiddenByTable = [](KoTextEditor *editor) {
        return editor->block().blockFormat().hasProperty(KoParagraphStyle::HiddenByTable);
    };
    {
        TestDocument doc;
        auto *editor = doc.textEditor();
        editor->insertText(u"Before"_s);
        editor->newLine();
        editor->insertTable(2, 2);
        const QTextTable *table = editor->currentTable();
        QVERIFY(table);
        const int beforeEnd = doc.m_document->firstBlock().length() - 1;

        // Left and right step over the hidden paragraph in both directions.
        editor->setPosition(beforeEnd);
        QVERIFY(editor->movePosition(QTextCursor::Right));
        QCOMPARE(editor->currentTable(), table);
        QVERIFY(editor->movePosition(QTextCursor::Left));
        QCOMPARE(editor->position(), beforeEnd);
        QVERIFY(!hiddenByTable(editor));

        // So do up and down.
        QVERIFY(editor->movePosition(QTextCursor::Down));
        QCOMPARE(editor->currentTable(), table);
        editor->setPosition(table->cellAt(0, 0).firstPosition());
        QVERIFY(editor->movePosition(QTextCursor::Up));
        QVERIFY(!editor->currentTable());
        QVERIFY(!hiddenByTable(editor));
    }
    {
        // Above a table at the start of the document, the hidden paragraph is where text goes.
        TestDocument doc;
        auto *editor = doc.textEditor();
        editor->insertTable(2, 2);
        editor->setPosition(editor->currentTable()->cellAt(0, 0).firstPosition());
        QVERIFY(editor->movePosition(QTextCursor::Left));
        QVERIFY(!editor->currentTable());
        QVERIFY(hiddenByTable(editor));
    }
}

void TestKoTextEditor::testRenameSectionAnnihilation()
{
    TestDocument doc;
    KoTextEditor *editor = doc.textEditor();
    KoSection *section = doc.sectionModel()->createSection(editor->constCursor(), nullptr, u"old"_s);
    KUndo2QStack *undoStack = KoTextDocument(doc.m_document).undoStack();

    editor->renameSection(section, u"new"_s);
    QCOMPARE(section->name(), u"new"_s);
    QCOMPARE(undoStack->count(), 1);

    editor->renameSection(section, u"old"_s);
    QCOMPARE(section->name(), u"old"_s);
    QCOMPARE(undoStack->count(), 0);
}

void TestKoTextEditor::pushSectionStart(int num, KoSection *sec, KoTextEditor *editor)
{
    editor->insertText(QString("[ %1").arg(num));

    QTextBlockFormat fmt = editor->blockFormat();
    KoSectionUtils::setSectionStartings(fmt, QList<KoSection *>() << sec);
    editor->setBlockFormat(fmt);

    editor->insertText("\n");
    fmt.clearProperty(KoParagraphStyle::SectionEndings);
    fmt.clearProperty(KoParagraphStyle::SectionStartings);
    editor->setBlockFormat(fmt);
}

void TestKoTextEditor::pushSectionEnd(int num, KoSectionEnd *secEnd, KoTextEditor *editor)
{
    editor->insertText(QString("%1 ]").arg(num));

    QTextBlockFormat fmt = editor->blockFormat();
    KoSectionUtils::setSectionEndings(fmt, QList<KoSectionEnd *>() << secEnd);
    editor->setBlockFormat(fmt);
    secEnd->correspondingSection()->setKeepEndBound(true);

    editor->insertText("\n");
    fmt.clearProperty(KoParagraphStyle::SectionEndings);
    fmt.clearProperty(KoParagraphStyle::SectionStartings);
    editor->setBlockFormat(fmt);
}

void TestKoTextEditor::formSectionTestDocument(TestDocument *doc)
{
    // Here we are going to create next document with nested sections:
    //      ** offset  ** block num
    // [ 0P     0           0
    // [ 1P     4           1
    // [ 2P     8           2
    // 2 ]P     12          3
    // 1 ]P     16          4
    // [ 3P     20          5
    // 3 ]P     24          6
    // [ 4P     28          7
    // 4 ]P     32          8
    // 0 ]P     36          9
    // (**empty_block**)    10
    //
    // Sections will receive names "0", "1", etc.
    // [ and ] is actual text, not a sign!

    KoTextEditor *editor = doc->textEditor();

    const int TOTAL_SECTIONS = 5;
    KoSection *sec[TOTAL_SECTIONS];
    KoSectionEnd *secEnd[TOTAL_SECTIONS];

    sec[0] = doc->sectionModel()->createSection(editor->constCursor(), nullptr, QString::number(0));
    pushSectionStart(0, sec[0], editor);

    sec[1] = doc->sectionModel()->createSection(editor->constCursor(), sec[0], QString::number(1));
    pushSectionStart(1, sec[1], editor);

    sec[2] = doc->sectionModel()->createSection(editor->constCursor(), sec[1], QString::number(2));
    pushSectionStart(2, sec[2], editor);

    secEnd[2] = doc->sectionModel()->createSectionEnd(sec[2]);
    pushSectionEnd(2, secEnd[2], editor);

    secEnd[1] = doc->sectionModel()->createSectionEnd(sec[1]);
    pushSectionEnd(1, secEnd[1], editor);

    sec[3] = doc->sectionModel()->createSection(editor->constCursor(), sec[0], QString::number(3));
    pushSectionStart(3, sec[3], editor);

    secEnd[3] = doc->sectionModel()->createSectionEnd(sec[3]);
    pushSectionEnd(3, secEnd[3], editor);

    sec[4] = doc->sectionModel()->createSection(editor->constCursor(), sec[0], QString::number(4));
    pushSectionStart(4, sec[4], editor);

    secEnd[4] = doc->sectionModel()->createSectionEnd(sec[4]);
    pushSectionEnd(4, secEnd[4], editor);

    secEnd[0] = doc->sectionModel()->createSectionEnd(sec[0]);
    pushSectionEnd(0, secEnd[0], editor);

    doc->sectionModel()->allowMovingEndBound();
}

bool TestKoTextEditor::checkStartings(const QVector<QString> &needStartings, KoTextEditor *editor)
{
    QList<KoSection *> lst = KoSectionUtils::sectionStartings(editor->blockFormat());

    if (lst.size() != needStartings.size()) {
        debugText << QString(
                         "Startings list size is wrong."
                         " Found %1, Expected %2.")
                         .arg(lst.size())
                         .arg(needStartings.size());
        return false;
    }

    for (int i = 0; i < needStartings.size(); i++) {
        if (lst[i]->name() != needStartings[i]) {
            debugText << QString(
                             "Found unexpected section starting."
                             " Expected %1 section.")
                             .arg(needStartings[i]);
            return false;
        }
    }

    return true;
}

bool TestKoTextEditor::checkEndings(const QVector<QString> &needEndings, KoTextEditor *editor)
{
    QList<KoSectionEnd *> lst = KoSectionUtils::sectionEndings(editor->blockFormat());

    if (lst.size() != needEndings.size()) {
        debugText << QString(
                         "Endings list size is wrong."
                         " Found %1, expected %2.")
                         .arg(lst.size())
                         .arg(needEndings.size());
        return false;
    }

    for (int i = 0; i < needEndings.size(); i++) {
        if (lst[i]->correspondingSection()->name() != needEndings[i]) {
            debugText << QString(
                             "Found unexpected section ending."
                             " Expected %1 section.")
                             .arg(needEndings[i]);
            return false;
        }
    }

    return true;
}

void TestKoTextEditor::checkSectionFormattingLevel(TestDocument *doc,
                                                   int neededBlockCount,
                                                   const QVector<QVector<QString>> &needStartings,
                                                   const QVector<QVector<QString>> &needEndings)
{
    // Assuming here that we can check names of the sections
    // instead of actual pointers. This seems to be true for now.
    QCOMPARE(needStartings.size(), neededBlockCount);
    QCOMPARE(needEndings.size(), neededBlockCount);

    KoTextEditor *editor = doc->textEditor();
    editor->movePosition(QTextCursor::Start);

    QCOMPARE(doc->m_document->blockCount(), neededBlockCount);
    for (int i = 0; i < doc->m_document->blockCount(); i++) {
        if (!checkStartings(needStartings[i], editor) || !checkEndings(needEndings[i], editor)) {
            QFAIL("Wrong section information.");
        }
        editor->movePosition(QTextCursor::NextBlock);
    }
}

void TestKoTextEditor::checkSectionModelLevelRecursive(QModelIndex index, TestKoTextEditor::SectionHandle *handle)
{
    QCOMPARE(index.data(KoSectionModel::PointerRole).value<KoSection *>(), handle->sec);
    QCOMPARE(index.model()->rowCount(index), handle->children.size());
    QModelIndex parent = index.parent();
    QCOMPARE(parent.data(KoSectionModel::PointerRole).value<KoSection *>(), handle->parent);
    for (int i = 0; i < handle->children.size(); i++) {
        checkSectionModelLevelRecursive(index.model()->index(i, 0, index), handle->children[i]);
    }
}

void TestKoTextEditor::checkSectionModelLevel(TestDocument *doc)
{
    // Assuming here that Formatting level is OK
    // Below I will rebuild sections structure from scratch
    // and compare it then with a KoSectionModel

    QVector<SectionHandle *> allSections, rootSections;
    QStack<SectionHandle *> sectionStack;

    QTextBlock curBlock = doc->m_document->firstBlock();
    // This kind of cycle should visit all blocks
    // including ones in tables and frames.
    while (curBlock.isValid()) {
        QList<KoSection *> secStartings = KoSectionUtils::sectionStartings(curBlock.blockFormat());
        QList<KoSectionEnd *> secEndings = KoSectionUtils::sectionEndings(curBlock.blockFormat());

        for (KoSection *sec : std::as_const(secStartings)) {
            SectionHandle *handle = new SectionHandle(sec);
            if (sectionStack.empty()) {
                rootSections.push_back(handle);
                handle->parent = nullptr;
            } else {
                sectionStack.top()->children.push_back(handle);
                handle->parent = sectionStack.top()->sec;
            }

            allSections.push_back(handle);
            sectionStack.push(handle);
        }

        sectionStack.resize(sectionStack.size() - secEndings.size());

        curBlock = curBlock.next();
    }

    // Now lets compare built tree with KoSectionModel
    KoSectionModel *model = doc->sectionModel();
    QCOMPARE(model->rowCount(), rootSections.size());
    for (int i = 0; i < rootSections.size(); i++) {
        checkSectionModelLevelRecursive(model->index(i, 0), rootSections[i]);
    }

    for (SectionHandle *handle : std::as_const(allSections)) {
        delete handle;
    }
}

void TestKoTextEditor::dumpSectionFormattingLevel(TestDocument *doc)
{
    QString result;
    result += QString("QTest::newRow(\"%1\") << %2\n").arg(QTest::currentDataTag()).arg(doc->m_document->blockCount());
    result += "    << (QVector< QVector<QString> >()\n";
    QTextBlock curBlock = doc->m_document->firstBlock();
    // This kind of cycle should visit all blocks
    // including ones in tables and frames.
    while (curBlock.isValid()) {
        result += "    << (QVector<QString>()";
        QList<KoSection *> l = KoSectionUtils::sectionStartings(curBlock.blockFormat());
        for (KoSection *s : std::as_const(l)) {
            result += QString(" << \"%1\"").arg(s->name());
        }
        result += ")";
        curBlock = curBlock.next();
        if (curBlock.isValid()) {
            result += "\n";
        } else {
            result += ")\n";
        }
    }

    result += "    << (QVector< QVector<QString> >()\n";
    curBlock = doc->m_document->firstBlock();
    while (curBlock.isValid()) {
        result += "    << (QVector<QString>()";
        QList<KoSectionEnd *> l = KoSectionUtils::sectionEndings(curBlock.blockFormat());
        for (KoSectionEnd *e : std::as_const(l)) {
            result += QString(" << \"%1\"").arg(e->correspondingSection()->name());
        }
        result += ")";
        curBlock = curBlock.next();
        if (curBlock.isValid()) {
            result += "\n";
        } else {
            result += ")\n";
        }
    }
    result += ";";

    QFile out(QString("dump_%1.txt").arg(QTest::currentDataTag()));
    if (out.open(QIODevice::ReadWrite)) {
        QTextStream(&out) << result;
    }
    out.close();
}

void TestKoTextEditor::checkSectionTestDocument(TestDocument *doc)
{
    int neededBlockCount = 11;
    QVector<QVector<QString>> needStartings = QVector<QVector<QString>>()
        << (QVector<QString>() << "0") << (QVector<QString>() << "1") << (QVector<QString>() << "2") << (QVector<QString>()) << (QVector<QString>())
        << (QVector<QString>() << "3") << (QVector<QString>()) << (QVector<QString>() << "4") << (QVector<QString>()) << (QVector<QString>())
        << (QVector<QString>());
    QVector<QVector<QString>> needEndings = QVector<QVector<QString>>()
        << (QVector<QString>()) << (QVector<QString>()) << (QVector<QString>()) << (QVector<QString>() << "2") << (QVector<QString>() << "1")
        << (QVector<QString>()) << (QVector<QString>() << "3") << (QVector<QString>()) << (QVector<QString>() << "4") << (QVector<QString>() << "0")
        << (QVector<QString>());

    checkSectionFormattingLevel(doc, neededBlockCount, needStartings, needEndings);
    checkSectionModelLevel(doc);
}

void TestKoTextEditor::testBasicSectionCreation()
{
    TestDocument doc;
    formSectionTestDocument(&doc);
    checkSectionTestDocument(&doc);
}

#include "TestInsertSectionHandling_data.cpp"

void TestKoTextEditor::testInsertSectionHandling()
{
    TestDocument doc;
    formSectionTestDocument(&doc);

    KoTextEditor *editor = doc.textEditor();

    QFETCH(int, insertPosition);
    editor->setPosition(insertPosition);
    editor->newSection();

    QFETCH(int, neededBlockCount);
    QFETCH(QVector<QVector<QString>>, needStartings);
    QFETCH(QVector<QVector<QString>>, needEndings);
    checkSectionFormattingLevel(&doc, neededBlockCount, needStartings, needEndings);
    checkSectionModelLevel(&doc);

    // undo changes and check a source document
    KoTextDocument(doc.m_document).undoStack()->undo();
    checkSectionTestDocument(&doc);
}

#include "TestDeleteSectionHandling_data.cpp"

// This test tests delete handling only on Formatting Level
// See KoSectionModel
void TestKoTextEditor::testDeleteSectionHandling()
{
    testBasicSectionCreation();
    // create a document
    TestDocument doc;
    formSectionTestDocument(&doc);
    KoTextEditor *editor = doc.textEditor();

    QFETCH(int, selectionStart);
    QFETCH(int, selectionEnd);
    QFETCH(int, neededBlockCount);
    QFETCH(QVector<QVector<QString>>, needStartings);
    QFETCH(QVector<QVector<QString>>, needEndings);

    // placing selection
    editor->setPosition(selectionStart);
    editor->movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, selectionEnd - selectionStart);

    // doing deletion
    editor->deleteChar();

    checkSectionFormattingLevel(&doc, neededBlockCount, needStartings, needEndings);
    checkSectionModelLevel(&doc);

    // undo changes and check a source document
    KoTextDocument(doc.m_document).undoStack()->undo();
    checkSectionTestDocument(&doc);
}

QTEST_MAIN(TestKoTextEditor)
