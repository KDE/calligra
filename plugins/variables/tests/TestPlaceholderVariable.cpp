// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include <QTest>

#include "../PlaceholderVariable.h"
#include "OdfRoundTripTestUtils.h"

#include <KoEmbeddedDocumentSaver.h>
#include <KoGenStyles.h>
#include <KoOdfLoadingContext.h>
#include <KoOdfStylesReader.h>
#include <KoShapeLoadingContext.h>
#include <KoShapeSavingContext.h>
#include <KoXmlNS.h>

using namespace Qt::StringLiterals;

class TestPlaceholderVariable : public QObject
{
    Q_OBJECT

private:
    static void load(PlaceholderVariable &var, const QString &xml)
    {
        KoXmlDocument doc;
        const KoXmlElement root = OdfTestUtils::parseXmlFragment(xml, doc);
        QVERIFY(!root.isNull());
        KoOdfStylesReader stylesReader;
        KoOdfLoadingContext odfContext(stylesReader, nullptr);
        KoShapeLoadingContext context(odfContext, nullptr);
        QVERIFY(var.loadOdf(KoXml::namedItemNS(root, KoXmlNS::text, "placeholder"), context));
    }

    static KoXmlElement save(PlaceholderVariable &var, KoXmlDocument &doc)
    {
        const KoXmlElement root = OdfTestUtils::writeAndReparse(
            "root",
            {{"text", KoXmlNS::text}},
            [&var](KoXmlWriter &writer) {
                KoGenStyles styles;
                KoEmbeddedDocumentSaver embeddedSaver;
                KoShapeSavingContext context(writer, styles, embeddedSaver);
                var.saveOdf(context);
            },
            doc);
        return KoXml::namedItemNS(root, KoXmlNS::text, "placeholder");
    }

private Q_SLOTS:
    void roundTrip()
    {
        PlaceholderVariable var;
        load(var,
             u"<root xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\">"
             "<text:placeholder text:placeholder-type=\"image\" text:description=\"Drop a picture\">&lt;Picture&gt;</text:placeholder>"
             "</root>"_s);
        QCOMPARE(var.value(), u"Picture"_s);
        QVERIFY(var.isPlaceholder());

        KoXmlDocument doc;
        const KoXmlElement saved = save(var, doc);
        QVERIFY(!saved.isNull());
        QCOMPARE(saved.attributeNS(KoXmlNS::text, u"placeholder-type"_s), u"image"_s);
        QCOMPARE(saved.attributeNS(KoXmlNS::text, u"description"_s), u"Drop a picture"_s);
        QCOMPARE(saved.text(), u"Picture"_s);
    }

    void unknownTypeFallsBackToText()
    {
        PlaceholderVariable var;
        load(var,
             u"<root xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\">"
             "<text:placeholder text:placeholder-type=\"bogus\">Title</text:placeholder>"
             "</root>"_s);
        QCOMPARE(var.value(), u"Title"_s);

        KoXmlDocument doc;
        const KoXmlElement saved = save(var, doc);
        QCOMPARE(saved.attributeNS(KoXmlNS::text, u"placeholder-type"_s), u"text"_s);
        QVERIFY(!saved.hasAttributeNS(KoXmlNS::text, u"description"_s));
    }
};

QTEST_MAIN(TestPlaceholderVariable)

#include "TestPlaceholderVariable.moc"
