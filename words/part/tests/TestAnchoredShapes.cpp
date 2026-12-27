// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "TestAnchoredShapes.h"

#include "MockPart.h"
#include "frames/KWFrame.h"
#include "frames/KWTextFrameSet.h"
#include <KWDocument.h>

#include <KoShape.h>
#include <KoShapeAnchor.h>
#include <KoShapeFactoryBase.h>
#include <KoShapeRegistry.h>
#include <KoStore.h>
#include <KoTextDocument.h>
#include <KoTextDocumentLayout.h>
#include <KoTextRangeManager.h>
#include <kundo2command.h>

#include <QBuffer>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>
#include <QTextDocument>

using namespace Qt::StringLiterals;

namespace
{
QByteArray content(const QByteArray &body)
{
    return R"(<?xml version="1.0" encoding="UTF-8"?>
<office:document-content xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0"
    xmlns:style="urn:oasis:names:tc:opendocument:xmlns:style:1.0"
    xmlns:text="urn:oasis:names:tc:opendocument:xmlns:text:1.0"
    xmlns:draw="urn:oasis:names:tc:opendocument:xmlns:drawing:1.0"
    xmlns:svg="urn:oasis:names:tc:opendocument:xmlns:svg-compatible:1.0"
    xmlns:xlink="http://www.w3.org/1999/xlink" office:version="1.3">
 <office:body><office:text>)"
        + body + R"(</office:text></office:body>
</office:document-content>)";
}

QByteArray image(const QByteArray &name, const QByteArray &anchor)
{
    return "<draw:frame draw:name=\"" + name + "\" text:anchor-type=\"" + anchor
        + R"(" svg:x="1cm" svg:y="1cm" svg:width="2cm" svg:height="2cm"><draw:image xlink:href="Pictures/image.png"/></draw:frame>)";
}

bool load(KWDocument &document, const QByteArray &body)
{
    QTemporaryDir directory;
    const QString path = directory.filePath(u"test.odt"_s);
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    QImage picture(20, 20, QImage::Format_RGB32);
    picture.fill(Qt::red);
    picture.save(&buffer, "PNG");

    const QByteArray manifest = R"(<?xml version="1.0" encoding="UTF-8"?>
<manifest:manifest xmlns:manifest="urn:oasis:names:tc:opendocument:xmlns:manifest:1.0" manifest:version="1.3">
 <manifest:file-entry manifest:full-path="/" manifest:media-type="application/vnd.oasis.opendocument.text"/>
 <manifest:file-entry manifest:full-path="content.xml" manifest:media-type="text/xml"/>
 <manifest:file-entry manifest:full-path="Pictures/image.png" manifest:media-type="image/png"/>
</manifest:manifest>)";

    std::unique_ptr<KoStore> store(KoStore::createStore(path, KoStore::Write, "application/vnd.oasis.opendocument.text", KoStore::Zip));
    for (const auto &[name, data] : {std::pair{u"content.xml"_s, content(body)}, {u"Pictures/image.png"_s, png}, {u"META-INF/manifest.xml"_s, manifest}}) {
        if (!store->open(name) || store->write(data) != data.size() || !store->close()) {
            return false;
        }
    }
    if (!store->finalize() || !document.openUrl(QUrl::fromLocalFile(path))) {
        return false;
    }
    static_cast<KoTextDocumentLayout *>(document.mainFrameSet()->document()->documentLayout())->layout();
    QCoreApplication::processEvents();
    return true;
}

QList<KoShape *> images(const KWDocument &document)
{
    QList<KoShape *> result;
    const auto frameSets = document.frameSets();
    for (const KWFrameSet *frameSet : frameSets) {
        if (frameSet->type() == Words::OtherFrameSet) {
            result += frameSet->shapes();
        }
    }
    return result;
}
}

void TestAnchoredShapes::testLoadedShapes_data()
{
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("anchor");
    QTest::newRow("paragraph") << "Some"_ba << "paragraph"_ba;
    QTest::newRow("character") << "Some"_ba << "char"_ba;
    QTest::newRow("as character") << "Some"_ba << "as-char"_ba;
    QTest::newRow("start of the paragraph") << ""_ba << "paragraph"_ba;
    QTest::newRow("character at the start") << ""_ba << "char"_ba;
}

void TestAnchoredShapes::testLoadedShapes()
{
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, anchor);

    MockPart part;
    KWDocument document(&part);
    QVERIFY(load(document, "<text:p>Before</text:p><text:p>" + before + image("a", anchor) + " text</text:p><text:p>After</text:p>"));

    const auto shapes = images(document);
    QCOMPARE(shapes.size(), 1);
    QVERIFY(shapes.first()->isVisible());
    QVERIFY(shapes.first()->parent());
}

void TestAnchoredShapes::testRemoveShapes()
{
    MockPart part;
    KWDocument document(&part);
    QVERIFY(load(document, "<text:p>One" + image("a", "paragraph") + image("b", "char") + " two" + image("c", "as-char") + "</text:p>"));
    const QTextDocument *text = document.mainFrameSet()->document();
    const auto shapes = images(document);
    QCOMPARE(shapes.size(), 3);
    QCOMPARE(document.textRangeManager()->textRanges(text).size(), 2);
    QCOMPARE(text->toPlainText().count(QChar::ObjectReplacementCharacter), 1);

    KUndo2Command command;
    document.shapesRemoved(shapes, &command);
    QCOMPARE(document.textRangeManager()->textRanges(text).size(), 0);
    QCOMPARE(text->toPlainText().count(QChar::ObjectReplacementCharacter), 0);

    command.undo();
    QCOMPARE(document.textRangeManager()->textRanges(text).size(), 2);
    QCOMPARE(text->toPlainText().count(QChar::ObjectReplacementCharacter), 1);
}

void TestAnchoredShapes::testTextFrames()
{
    // The root areas have to be deleted, which is checked by the leak sanitizer
    MockPart part;
    KWDocument document(&part);
    QVERIFY(load(document, "<text:p>Text</text:p>"));

    KoShapeFactoryBase *factory = KoShapeRegistry::instance()->value(u"TextShapeID"_s);
    QVERIFY(factory);
    QList<KoShape *> shapes;
    for (int i = 0; i < 3; i++) {
        shapes.append(factory->createDefaultShape(document.resourceManager()));
        shapes.last()->setSize({100, 50});
        shapes.last()->setPosition({50, 100.0 + i * 100});
    }
    auto box = new KWTextFrameSet(&document);
    for (KoShape *shape : std::as_const(shapes)) {
        new KWFrame(shape, box);
    }
    document.addFrameSet(box);
    QTextCursor(box->document()).insertText(u"Some text for the linked frames. "_s.repeated(10));
    auto layout = static_cast<KoTextDocumentLayout *>(box->document()->documentLayout());
    layout->layout();
    QCOMPARE(layout->rootAreas().size(), 3);

    // Without a layout in between
    delete shapes.takeLast();
    delete shapes.takeLast();
    QCOMPARE(box->shapeCount(), 1);
    layout->layout();
    QCOMPARE(layout->rootAreas().size(), 1);

    delete shapes.takeLast();
    QCOMPARE(box->shapeCount(), 0);
    QCOMPARE(layout->rootAreas().size(), 0);
}

QTEST_MAIN(TestAnchoredShapes)
