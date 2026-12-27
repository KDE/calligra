/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2006, 2009 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2007 Sebastian Sauer <mail@dipe.org>
 * SPDX-FileCopyrightText: 2007 Pierre Ducroquet <pinaraf@gmail.com>
 * SPDX-FileCopyrightText: 2008 Girish Ramakrishnan <girish@forwardbias.in>
 * SPDX-FileCopyrightText: 2009 KO GmbH <cbo@kogmbh.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoStyleManager.h"

#include "KoCharacterStyle.h"
#include "KoListLevelProperties.h"
#include "KoListStyle.h"
#include "KoParagraphStyle.h"
#include "KoSectionStyle.h"
#include "KoTableCellStyle.h"
#include "KoTableColumnStyle.h"
#include "KoTableRowStyle.h"
#include "KoTableStyle.h"
#include "KoTextTableTemplate.h"

#include <KoGenStyle.h>
#include <KoGenStyles.h>
#include <KoOdfBibliographyConfiguration.h>
#include <KoOdfNumberDefinition.h>
#include <KoShapeSavingContext.h>
#include <KoTextSharedSavingData.h>
#include <KoXmlWriter.h>

#include "TextDebug.h"
#include <KLocalizedString>
#include <QBuffer>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextTable>
#include <QUrl>

#include <algorithm>

class Q_DECL_HIDDEN KoStyleManager::Private
{
public:
    Private()
        : defaultCharacterStyle(nullptr)
        , defaultParagraphStyle(nullptr)
        , defaultListStyle(nullptr)
        , defaultOutlineStyle(nullptr)
        , outlineStyle(nullptr)
    {
    }

    ~Private()
    {
        qDeleteAll(automaticListStyles);
    }

    static int s_stylesNumber; // For giving out unique numbers to the styles for referencing

    QHash<int, KoCharacterStyle *> charStyles;
    QHash<int, KoParagraphStyle *> paragStyles;
    QHash<int, KoListStyle *> listStyles;
    QHash<int, KoListStyle *> automaticListStyles;
    QHash<int, KoTableStyle *> tableStyles;
    QHash<int, KoTableColumnStyle *> tableColumnStyles;
    QHash<int, KoTableRowStyle *> tableRowStyles;
    QHash<int, KoTableCellStyle *> tableCellStyles;
    QHash<int, KoSectionStyle *> sectionStyles;
    QHash<int, KoParagraphStyle *> unusedParagraphStyles;
    QHash<int, KoTextTableTemplate *> tableTemplates;

    KoCharacterStyle *defaultCharacterStyle;
    KoParagraphStyle *defaultParagraphStyle;
    KoListStyle *defaultListStyle;
    KoListStyle *defaultOutlineStyle;
    KoListStyle *outlineStyle;
    QList<int> defaultToCEntriesStyleId;
    QList<int> defaultBibEntriesStyleId;
    KoOdfNotesConfiguration *footNotesConfiguration;
    KoOdfNotesConfiguration *endNotesConfiguration;
    KoOdfBibliographyConfiguration *bibliographyConfiguration;

    QVector<int> m_usedCharacterStyles;
    QVector<int> m_usedParagraphStyles;
};

// static
int KoStyleManager::Private::s_stylesNumber = 100;

KoStyleManager::KoStyleManager(QObject *parent)
    : QObject(parent)
    , d(new Private())
{
    d->defaultCharacterStyle = new KoCharacterStyle(this);
    d->defaultCharacterStyle->setName(i18n("Default"));

    add(d->defaultCharacterStyle);

    d->defaultParagraphStyle = new KoParagraphStyle(this);
    d->defaultParagraphStyle->setName(i18n("Default"));

    add(d->defaultParagraphStyle);

    // TODO: also use the defaultstyles.xml mechanism. see KoOdfLoadingContext and KoTextSharedLoadingData
    d->defaultListStyle = new KoListStyle(this);
    const int margin = 10; // we specify the margin for the default list style(Note: Even ChangeListCommand has this value)
    const int maxListLevel = 10;
    for (int level = 1; level <= maxListLevel; level++) {
        KoListLevelProperties llp;
        llp.setLevel(level);
        llp.setStartValue(1);
        llp.setLabelType(KoListStyle::NumberLabelType);
        llp.setNumberFormat(KoOdfNumberDefinition::Numeric);
        llp.setListItemSuffix(".");
        llp.setAlignmentMode(true);
        llp.setLabelFollowedBy(KoListStyle::ListTab);
        llp.setTabStopPosition(margin * (level + 2));
        llp.setMargin(margin * (level + 1));
        llp.setTextIndent(margin);

        d->defaultListStyle->setLevelProperties(llp);
    }

    // default styles for ToCs
    int maxOutLineLevel = 10;
    for (int outlineLevel = 1; outlineLevel <= maxOutLineLevel; outlineLevel++) {
        KoParagraphStyle *style = new KoParagraphStyle();
        style->setName("Contents " + QString::number(outlineLevel));
        style->setLeftMargin(QTextLength(QTextLength::FixedLength, (outlineLevel - 1) * 8));
        add(style);
        d->defaultToCEntriesStyleId.append(style->styleId());
    }

    for (int typeIndex = 0; typeIndex < KoOdfBibliographyConfiguration::bibTypes.size(); typeIndex++) {
        KoParagraphStyle *style = new KoParagraphStyle();
        style->setName("Bibliography " + KoOdfBibliographyConfiguration::bibTypes.at(typeIndex));
        add(style);
        d->defaultBibEntriesStyleId.append(style->styleId());
    }

    d->footNotesConfiguration = new KoOdfNotesConfiguration(KoOdfNotesConfiguration::Footnote);
    d->endNotesConfiguration = new KoOdfNotesConfiguration(KoOdfNotesConfiguration::Endnote);

    KoParagraphStyle *style = new KoParagraphStyle();
    style->setName("Footnote");
    style->setParentStyle(d->defaultParagraphStyle);
    add(style);
    d->footNotesConfiguration->setDefaultNoteParagraphStyle(style);
    style = new KoParagraphStyle();
    style->setName("Endnote");
    style->setParentStyle(d->defaultParagraphStyle);
    add(style);
    d->endNotesConfiguration->setDefaultNoteParagraphStyle(style);
    KoCharacterStyle *cStyle = new KoCharacterStyle();
    cStyle->setName("Footnote anchor");
    cStyle->setVerticalAlignment(QTextCharFormat::AlignSuperScript);
    add(cStyle);
    d->footNotesConfiguration->setCitationBodyTextStyle(cStyle);
    cStyle = new KoCharacterStyle();
    cStyle->setName("Footnote Symbol");
    add(cStyle);
    d->footNotesConfiguration->setCitationTextStyle(cStyle);
    cStyle = new KoCharacterStyle();
    cStyle->setName("Endnote anchor");
    cStyle->setVerticalAlignment(QTextCharFormat::AlignSuperScript);
    add(cStyle);
    d->endNotesConfiguration->setCitationBodyTextStyle(cStyle);
    cStyle = new KoCharacterStyle();
    cStyle->setName("Endnote Symbol");
    add(cStyle);
    d->endNotesConfiguration->setCitationTextStyle(cStyle);

    d->bibliographyConfiguration = nullptr;
}

KoStyleManager::~KoStyleManager()
{
    delete d->footNotesConfiguration;
    delete d->endNotesConfiguration;
    delete d->bibliographyConfiguration;
    delete d;
}

void KoStyleManager::saveOdfDefaultStyles(KoShapeSavingContext &context)
{
    KoGenStyle pstyle(KoGenStyle::ParagraphStyle, "paragraph");
    pstyle.setDefaultStyle(true);
    d->defaultParagraphStyle->saveOdf(pstyle, context);
    if (!pstyle.isEmpty()) {
        context.mainStyles().insert(pstyle);
    }

    KoGenStyle tstyle(KoGenStyle::TextStyle, "text");
    tstyle.setDefaultStyle(true);
    d->defaultCharacterStyle->saveOdf(tstyle);
    if (!tstyle.isEmpty()) {
        context.mainStyles().insert(tstyle);
    }
}

void KoStyleManager::saveReferredStylesToOdf(KoShapeSavingContext &context)
{
    KoTextSharedSavingData *textSharedSavingData = nullptr;
    // we need KoTextSharedSavingData, so create it if not already there
    if (!(textSharedSavingData = dynamic_cast<KoTextSharedSavingData *>(context.sharedData(KOTEXT_SHARED_SAVING_ID)))) {
        textSharedSavingData = new KoTextSharedSavingData;
        context.addSharedData(KOTEXT_SHARED_SAVING_ID, textSharedSavingData);
    }

    QSet<KoParagraphStyle *> savedParaStyles;
    QVector<KoGenStyles::NamedStyle> namedStyles = context.mainStyles().styles(KoGenStyle::ParagraphAutoStyle);
    namedStyles += context.mainStyles().styles(KoGenStyle::ParagraphStyle);
    for (const KoGenStyles::NamedStyle &namedStyle : std::as_const(namedStyles)) {
        KoParagraphStyle *paraStyle = nullptr;
        // first find the parent style
        for (KoParagraphStyle *p : std::as_const(d->paragStyles)) {
            QString name(QString(QUrl::toPercentEncoding(p->name(), "", " ")).replace('%', '_'));

            if (name == namedStyle.style->parentName()) {
                paraStyle = p;
                break;
            }
        }
        // next save it and also parents to the parent
        while (paraStyle && !savedParaStyles.contains(paraStyle)) {
            QString name(QString(QUrl::toPercentEncoding(paraStyle->name(), "", " ")).replace('%', '_'));
            KoGenStyle style(KoGenStyle::ParagraphStyle, "paragraph");
            paraStyle->saveOdf(style, context);
            QString newName = context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
            textSharedSavingData->setStyleName(paraStyle->styleId(), newName);

            savedParaStyles.insert(paraStyle);
            paraStyle = paraStyle->parentStyle();
        }
    }

    QSet<KoCharacterStyle *> savedCharStyles;
    namedStyles = context.mainStyles().styles(KoGenStyle::TextAutoStyle);
    namedStyles += context.mainStyles().styles(KoGenStyle::TextStyle);

    for (const KoGenStyles::NamedStyle &namedStyle : std::as_const(namedStyles)) {
        KoCharacterStyle *charStyle = nullptr;
        // first find the parent style
        for (KoCharacterStyle *c : std::as_const(d->charStyles)) {
            QString name(QString(QUrl::toPercentEncoding(c->name(), "", " ")).replace('%', '_'));

            if (name == namedStyle.style->parentName()) {
                charStyle = c;
                break;
            }
        }
        // next save it and also parents to the parent
        while (charStyle && !savedCharStyles.contains(charStyle)) {
            QString name(QString(QUrl::toPercentEncoding(charStyle->name(), "", " ")).replace('%', '_'));
            KoGenStyle style(KoGenStyle::TextStyle, "text");
            charStyle->saveOdf(style);
            QString newName = context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
            textSharedSavingData->setStyleName(charStyle->styleId(), newName);

            savedCharStyles.insert(charStyle);
            charStyle = charStyle->parentStyle();
        }
    }
}

void KoStyleManager::saveOdf(KoShapeSavingContext &context)
{
    KoTextSharedSavingData *textSharedSavingData = nullptr;
    if (!(textSharedSavingData = dynamic_cast<KoTextSharedSavingData *>(context.sharedData(KOTEXT_SHARED_SAVING_ID)))) {
        textSharedSavingData = new KoTextSharedSavingData;
        context.addSharedData(KOTEXT_SHARED_SAVING_ID, textSharedSavingData);
    }

    saveOdfDefaultStyles(context);

    // don't save character styles that are already saved as part of a paragraph style
    QHash<KoParagraphStyle *, QString> savedNames;
    for (KoParagraphStyle *paragraphStyle : std::as_const(d->paragStyles)) {
        if (paragraphStyle == d->defaultParagraphStyle)
            continue;

        QString name(QString(QUrl::toPercentEncoding(paragraphStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty()) {
            name = 'P';
        }

        KoGenStyle style(KoGenStyle::ParagraphStyle, "paragraph");
        paragraphStyle->saveOdf(style, context);
        QString newName = context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
        textSharedSavingData->setStyleName(paragraphStyle->styleId(), newName);
        savedNames.insert(paragraphStyle, newName);
    }

    for (KoParagraphStyle *p : std::as_const(d->paragStyles)) {
        if (p->nextStyle() > 0 && savedNames.contains(p) && paragraphStyle(p->nextStyle())) {
            KoParagraphStyle *next = paragraphStyle(p->nextStyle());
            if (next == p) // this is the default
                continue;
            context.mainStyles().insertStyleRelation(savedNames.value(p), savedNames.value(next), "paragraph", "style:next-style-name");
        }
        const auto parent = savedNames.constFind(p->parentStyle());
        if (parent != savedNames.cend() && savedNames.contains(p) && *parent != savedNames.value(p)) {
            context.mainStyles().insertStyleRelation(savedNames.value(p), *parent, "paragraph", "style:parent-style-name");
        }
    }

    QHash<const KoCharacterStyle *, QString> savedCharacterNames;
    for (KoCharacterStyle *characterStyle : std::as_const(d->charStyles)) {
        if (characterStyle == d->defaultCharacterStyle)
            continue;

        QString name(QString(QUrl::toPercentEncoding(characterStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty()) {
            name = 'T';
        }

        KoGenStyle style(KoGenStyle::ParagraphStyle, "text");
        characterStyle->saveOdf(style);
        QString newName = context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
        textSharedSavingData->setStyleName(characterStyle->styleId(), newName);
        savedCharacterNames.insert(characterStyle, newName);
    }

    for (auto it = savedCharacterNames.cbegin(); it != savedCharacterNames.cend(); ++it) {
        const auto parent = savedCharacterNames.constFind(it.key()->parentStyle());
        if (parent != savedCharacterNames.cend() && *parent != it.value()) {
            context.mainStyles().insertStyleRelation(it.value(), *parent, "text", "style:parent-style-name");
        }
    }

    for (KoListStyle *listStyle : std::as_const(d->listStyles)) {
        if (listStyle == d->defaultListStyle)
            continue;
        QString name(QString(QUrl::toPercentEncoding(listStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = 'L';

        KoGenStyle style(KoGenStyle::ListStyle);
        listStyle->saveOdf(style, context);
        context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
        QString newName = context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
        textSharedSavingData->setStyleName(listStyle->styleId(), newName);
    }

    for (KoTableStyle *tableStyle : std::as_const(d->tableStyles)) {
        QString name(QString(QUrl::toPercentEncoding(tableStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = 'T'; // TODO is this correct?

        KoGenStyle style(KoGenStyle::TableStyle, "table");
        tableStyle->saveOdf(style);
        context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
    }

    for (KoTableColumnStyle *tableColumnStyle : std::as_const(d->tableColumnStyles)) {
        QString name(QString(QUrl::toPercentEncoding(tableColumnStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = 'T'; // TODO is this correct?

        KoGenStyle style(KoGenStyle::TableColumnStyle, "table-column");
        tableColumnStyle->saveOdf(style);
        context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
    }

    for (KoTableRowStyle *tableRowStyle : std::as_const(d->tableRowStyles)) {
        QString name(QString(QUrl::toPercentEncoding(tableRowStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = 'T'; // TODO is this correct?

        KoGenStyle style(KoGenStyle::TableRowStyle, "table-row");
        tableRowStyle->saveOdf(style);
        context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
    }

    for (KoTableCellStyle *tableCellStyle : std::as_const(d->tableCellStyles)) {
        QString name(QString(QUrl::toPercentEncoding(tableCellStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = "T."; // TODO is this correct?

        KoGenStyle style(KoGenStyle::TableCellStyle, "table-cell");
        tableCellStyle->saveOdf(style, context);
        QString newName = context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
        textSharedSavingData->setStyleName(tableCellStyle->styleId(), newName);
    }

    for (KoSectionStyle *sectionStyle : std::as_const(d->sectionStyles)) {
        QString name(QString(QUrl::toPercentEncoding(sectionStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = "T."; // TODO is this correct?

        KoGenStyle style(KoGenStyle::SectionStyle, "section");
        sectionStyle->saveOdf(style);
        context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
    }

    // save note configuration in styles.xml
    if (d->footNotesConfiguration) {
        QBuffer xmlBufferFootNote;
        KoXmlWriter xmlWriter(&xmlBufferFootNote);
        d->footNotesConfiguration->saveOdf(&xmlWriter);
        context.mainStyles().insertRawOdfStyles(KoGenStyles::DocumentStyles, xmlBufferFootNote.data());
    }

    if (d->endNotesConfiguration) {
        QBuffer xmlBufferEndNote;
        KoXmlWriter xmlWriter(&xmlBufferEndNote);
        d->endNotesConfiguration->saveOdf(&xmlWriter);
        context.mainStyles().insertRawOdfStyles(KoGenStyles::DocumentStyles, xmlBufferEndNote.data());
    }

    if (d->bibliographyConfiguration) {
        QBuffer xmlBufferBib;
        KoXmlWriter xmlWriter(&xmlBufferBib);
        d->bibliographyConfiguration->saveOdf(&xmlWriter);
        context.mainStyles().insertRawOdfStyles(KoGenStyles::DocumentStyles, xmlBufferBib.data());
    }

    if (d->outlineStyle) {
        QString name(QString(QUrl::toPercentEncoding(d->outlineStyle->name(), "", " ")).replace('%', '_'));
        if (name.isEmpty())
            name = 'O';

        KoGenStyle style(KoGenStyle::OutlineLevelStyle);
        d->outlineStyle->saveOdf(style, context);
        context.mainStyles().insert(style, name, KoGenStyles::DontAddNumberToName);
    }

    for (KoTextTableTemplate *textTableTemplate : std::as_const(d->tableTemplates)) {
        QBuffer xmlBufferTableTemplate;
        KoXmlWriter xmlWriter(&xmlBufferTableTemplate);
        textTableTemplate->saveOdf(&xmlWriter, textSharedSavingData);
        context.mainStyles().insertRawOdfStyles(KoGenStyles::DocumentStyles, xmlBufferTableTemplate.data());
    }
}

void KoStyleManager::add(KoCharacterStyle *style)
{
    if (d->charStyles.key(style, -1) != -1) {
        return;
    }
    if (characterStyle(style->name())) {
        return;
    }
    style->setParent(this);
    style->setStyleId(d->s_stylesNumber);
    d->charStyles.insert(d->s_stylesNumber, style);

    if (style != defaultCharacterStyle()) { // defaultStyle should not be user visible
        if (style->isApplied() && !d->m_usedCharacterStyles.contains(d->s_stylesNumber)) {
            d->m_usedCharacterStyles.append(d->s_stylesNumber);
        }
        connect(style, &KoCharacterStyle::styleApplied, this, &KoStyleManager::slotAppliedCharacterStyle);
    }

    ++d->s_stylesNumber;
    Q_EMIT characterStyleAdded(style);
}

void KoStyleManager::add(KoParagraphStyle *style)
{
    if (d->paragStyles.key(style, -1) != -1) {
        return;
    }
    if (paragraphStyle(style->name())) {
        return;
    }
    style->setParent(this);
    // Adding the parents below also gives out ids
    const int id = d->s_stylesNumber++;
    style->setStyleId(id);
    d->paragStyles.insert(id, style);

    if (style->listStyle() && style->listStyle()->styleId() == 0)
        add(style->listStyle());
    KoParagraphStyle *root = style;
    while (root->parentStyle()) {
        root = root->parentStyle();
        if (root->styleId() == 0)
            add(root);
    }

    if (style != defaultParagraphStyle()) { // defaultStyle should not be user visible
        if (style->isApplied() && !d->m_usedParagraphStyles.contains(id)) {
            d->m_usedParagraphStyles.append(id);
        }
        connect(style, &KoParagraphStyle::styleApplied, this, &KoStyleManager::slotAppliedParagraphStyle);
    }

    Q_EMIT paragraphStyleAdded(style);
}

void KoStyleManager::add(KoListStyle *style)
{
    if (d->listStyles.key(style, -1) != -1)
        return;
    style->setParent(this);
    style->setStyleId(d->s_stylesNumber);
    d->listStyles.insert(d->s_stylesNumber, style);

    ++d->s_stylesNumber;
    Q_EMIT listStyleAdded(style);
}

void KoStyleManager::addAutomaticListStyle(KoListStyle *style)
{
    if (d->automaticListStyles.key(style, -1) != -1)
        return;
    style->setStyleId(d->s_stylesNumber);
    d->automaticListStyles.insert(d->s_stylesNumber, style);
    ++d->s_stylesNumber;
}

void KoStyleManager::add(KoTableStyle *style)
{
    if (d->tableStyles.key(style, -1) != -1)
        return;
    style->setParent(this);
    style->setStyleId(d->s_stylesNumber);
    d->tableStyles.insert(d->s_stylesNumber, style);
    ++d->s_stylesNumber;
    Q_EMIT tableStyleAdded(style);
}

void KoStyleManager::add(KoTableColumnStyle *style)
{
    if (d->tableColumnStyles.key(style, -1) != -1)
        return;
    style->setStyleId(d->s_stylesNumber);
    d->tableColumnStyles.insert(d->s_stylesNumber, style);
    ++d->s_stylesNumber;
    Q_EMIT tableColumnStyleAdded(style);
}

void KoStyleManager::add(KoTableRowStyle *style)
{
    if (d->tableRowStyles.key(style, -1) != -1)
        return;
    style->setStyleId(d->s_stylesNumber);
    d->tableRowStyles.insert(d->s_stylesNumber, style);
    ++d->s_stylesNumber;
    Q_EMIT tableRowStyleAdded(style);
}

void KoStyleManager::add(KoTableCellStyle *style)
{
    if (d->tableCellStyles.key(style, -1) != -1)
        return;
    style->setParent(this);
    style->setStyleId(d->s_stylesNumber);
    d->tableCellStyles.insert(d->s_stylesNumber, style);
    ++d->s_stylesNumber;
    Q_EMIT tableCellStyleAdded(style);
}

void KoStyleManager::add(KoSectionStyle *style)
{
    if (d->sectionStyles.key(style, -1) != -1)
        return;
    style->setParent(this);
    style->setStyleId(d->s_stylesNumber);
    d->sectionStyles.insert(d->s_stylesNumber, style);
    ++d->s_stylesNumber;
    Q_EMIT sectionStyleAdded(style);
}

void KoStyleManager::add(KoTextTableTemplate *tableTemplate)
{
    if (d->tableTemplates.key(tableTemplate, -1) != -1) {
        return;
    }

    tableTemplate->setParent(this);
    tableTemplate->setStyleId(d->s_stylesNumber);

    d->tableTemplates.insert(d->s_stylesNumber, tableTemplate);
    ++d->s_stylesNumber;
}

void KoStyleManager::slotAppliedParagraphStyle(const KoParagraphStyle *style)
{
    d->m_usedParagraphStyles.append(style->styleId());
    Q_EMIT paragraphStyleApplied(style);
}

void KoStyleManager::slotAppliedCharacterStyle(const KoCharacterStyle *style)
{
    d->m_usedCharacterStyles.append(style->styleId());
    Q_EMIT characterStyleApplied(style);
}

void KoStyleManager::setNotesConfiguration(KoOdfNotesConfiguration *notesConfiguration)
{
    if (notesConfiguration->noteClass() == KoOdfNotesConfiguration::Footnote) {
        delete d->footNotesConfiguration;
        d->footNotesConfiguration = notesConfiguration;
    } else if (notesConfiguration->noteClass() == KoOdfNotesConfiguration::Endnote) {
        delete d->endNotesConfiguration;
        d->endNotesConfiguration = notesConfiguration;
    }
}

void KoStyleManager::setBibliographyConfiguration(KoOdfBibliographyConfiguration *bibliographyConfiguration)
{
    if (d->bibliographyConfiguration != bibliographyConfiguration) {
        delete d->bibliographyConfiguration;
    }
    d->bibliographyConfiguration = bibliographyConfiguration;
}

void KoStyleManager::remove(KoCharacterStyle *style)
{
    if (!style) {
        return;
    }

    if (d->charStyles.remove(style->styleId())) {
        Q_EMIT characterStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoParagraphStyle *style)
{
    if (!style) {
        return;
    }

    if (d->paragStyles.remove(style->styleId())) {
        Q_EMIT paragraphStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoListStyle *style)
{
    if (!style) {
        return;
    }

    if (d->listStyles.remove(style->styleId())) {
        Q_EMIT listStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoTableStyle *style)
{
    if (!style) {
        return;
    }

    if (d->tableStyles.remove(style->styleId())) {
        Q_EMIT tableStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoTableColumnStyle *style)
{
    if (!style) {
        return;
    }

    if (d->tableColumnStyles.remove(style->styleId())) {
        Q_EMIT tableColumnStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoTableRowStyle *style)
{
    if (!style) {
        return;
    }

    if (d->tableRowStyles.remove(style->styleId())) {
        Q_EMIT tableRowStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoTableCellStyle *style)
{
    if (!style) {
        return;
    }

    if (d->tableCellStyles.remove(style->styleId())) {
        Q_EMIT tableCellStyleRemoved(style);
    }
}

void KoStyleManager::remove(KoSectionStyle *style)
{
    if (!style) {
        return;
    }

    if (d->sectionStyles.remove(style->styleId())) {
        Q_EMIT sectionStyleRemoved(style);
    }
}

void KoStyleManager::alteredStyle(const KoParagraphStyle *newStyle)
{
    Q_ASSERT(newStyle);
    if (!newStyle) {
        return;
    }

    int id = newStyle->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    KoParagraphStyle *style = paragraphStyle(id);
    Q_EMIT paragraphStyleHasChanged(id, style, newStyle);

    // check if anyone that uses 'style' as a parent needs to be flagged as changed as well.
    for (const KoParagraphStyle *ps : std::as_const(d->paragStyles)) {
        if (ps->parentStyle() == style)
            alteredStyle(ps); // since it's our own copy it will only be flagged
    }
}

void KoStyleManager::alteredStyle(const KoCharacterStyle *newStyle)
{
    Q_ASSERT(newStyle);
    if (!newStyle) {
        return;
    }

    int id = newStyle->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    KoCharacterStyle *style = characterStyle(id);
    Q_EMIT characterStyleHasChanged(id, style, newStyle);

    // check if anyone that uses 'style' as a parent needs to be flagged as changed as well.
    for (const KoCharacterStyle *cs : std::as_const(d->charStyles)) {
        if (cs->parentStyle() == style)
            alteredStyle(cs); // since it's our own copy it will only be flagged
    }
}

void KoStyleManager::alteredStyle(const KoListStyle *style)
{
    Q_ASSERT(style);
    if (!style) {
        return;
    }

    int id = style->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    Q_EMIT styleHasChanged(id);
}

void KoStyleManager::alteredStyle(const KoTableStyle *style)
{
    Q_ASSERT(style);
    if (!style) {
        return;
    }

    int id = style->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    Q_EMIT styleHasChanged(id);
}

void KoStyleManager::alteredStyle(const KoTableColumnStyle *style)
{
    Q_ASSERT(style);
    if (!style) {
        return;
    }

    int id = style->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    Q_EMIT styleHasChanged(id);
}

void KoStyleManager::alteredStyle(const KoTableRowStyle *style)
{
    Q_ASSERT(style);
    if (!style) {
        return;
    }

    int id = style->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    Q_EMIT styleHasChanged(id);
}

void KoStyleManager::alteredStyle(const KoTableCellStyle *style)
{
    Q_ASSERT(style);
    if (!style) {
        return;
    }

    int id = style->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    Q_EMIT styleHasChanged(id);
}

void KoStyleManager::alteredStyle(const KoSectionStyle *style)
{
    Q_ASSERT(style);
    int id = style->styleId();
    if (id <= 0) {
        warnText << "alteredStyle received from a non registered style!";
        return;
    }
    Q_EMIT styleHasChanged(id);
}

void KoStyleManager::beginEdit()
{
    Q_EMIT editHasBegun();
}

void KoStyleManager::endEdit()
{
    Q_EMIT editHasEnded();
}

KoCharacterStyle *KoStyleManager::characterStyle(int id) const
{
    return d->charStyles.value(id);
}

KoParagraphStyle *KoStyleManager::paragraphStyle(int id) const
{
    return d->paragStyles.value(id);
}

KoListStyle *KoStyleManager::listStyle(int id) const
{
    return d->listStyles.value(id);
}

KoListStyle *KoStyleManager::listStyle(int id, bool *automatic) const
{
    if (KoListStyle *style = listStyle(id)) {
        *automatic = false;
        return style;
    }

    KoListStyle *style = d->automaticListStyles.value(id);

    if (style) {
        *automatic = true;
    } else {
        // *automatic is unchanged
    }
    return style;
}

KoTableStyle *KoStyleManager::tableStyle(int id) const
{
    return d->tableStyles.value(id);
}

KoTableColumnStyle *KoStyleManager::tableColumnStyle(int id) const
{
    return d->tableColumnStyles.value(id);
}

KoTableRowStyle *KoStyleManager::tableRowStyle(int id) const
{
    return d->tableRowStyles.value(id);
}

KoTableCellStyle *KoStyleManager::tableCellStyle(int id) const
{
    return d->tableCellStyles.value(id);
}

KoTableCellStyle *KoStyleManager::tableTemplateCellStyle(const QTextTable *table, const QTextTableCell &cell) const
{
    const QTextTableFormat format = table->format();
    const KoTextTableTemplate *tableTemplate =
        format.hasProperty(KoTableStyle::TableTemplate) ? this->tableTemplate(format.intProperty(KoTableStyle::TableTemplate)) : nullptr;
    const int styleId = tableTemplate ? tableTemplate->cellStyleId(format, cell.row(), cell.column(), table->rows(), table->columns()) : 0;
    return styleId ? tableCellStyle(styleId) : nullptr;
}

QTextCharFormat KoStyleManager::tableTemplateTextFormat(const QTextBlock &block, const QTextCharFormat &format) const
{
    const QTextTable *table = QTextCursor(block).currentTable();
    const KoTableCellStyle *style = table ? tableTemplateCellStyle(table, table->cellAt(block.position())) : nullptr;
    if (!style || !style->paragraphStyle()) {
        return {};
    }
    QTextCharFormat templateFormat;
    style->paragraphStyle()->KoCharacterStyle::applyStyle(templateFormat);
    if (templateFormat.properties().isEmpty()) {
        return {};
    }
    // Text carries the properties of its paragraph style too; only those it changes are its own.
    QTextCharFormat inherited;
    if (const KoParagraphStyle *defaultStyle = defaultParagraphStyle()) {
        defaultStyle->KoCharacterStyle::applyStyle(inherited);
    }
    if (const KoParagraphStyle *blockStyle = paragraphStyle(block.blockFormat().intProperty(KoParagraphStyle::StyleId))) {
        blockStyle->KoCharacterStyle::applyStyle(inherited);
    }
    const auto properties = format.properties();
    for (auto property = properties.cbegin(); property != properties.cend(); ++property) {
        if (inherited.property(property.key()) != property.value()) {
            templateFormat.clearProperty(property.key());
        }
    }
    return templateFormat;
}

KoSectionStyle *KoStyleManager::sectionStyle(int id) const
{
    return d->sectionStyles.value(id);
}

KoCharacterStyle *KoStyleManager::characterStyle(const QString &name) const
{
    for (KoCharacterStyle *style : std::as_const(d->charStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoParagraphStyle *KoStyleManager::paragraphStyle(const QString &name) const
{
    for (KoParagraphStyle *style : std::as_const(d->paragStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoListStyle *KoStyleManager::listStyle(const QString &name) const
{
    for (KoListStyle *style : std::as_const(d->listStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoTableStyle *KoStyleManager::tableStyle(const QString &name) const
{
    for (KoTableStyle *style : std::as_const(d->tableStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoTableColumnStyle *KoStyleManager::tableColumnStyle(const QString &name) const
{
    for (KoTableColumnStyle *style : std::as_const(d->tableColumnStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoTableRowStyle *KoStyleManager::tableRowStyle(const QString &name) const
{
    for (KoTableRowStyle *style : std::as_const(d->tableRowStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoTableCellStyle *KoStyleManager::tableCellStyle(const QString &name) const
{
    for (KoTableCellStyle *style : std::as_const(d->tableCellStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoSectionStyle *KoStyleManager::sectionStyle(const QString &name) const
{
    for (KoSectionStyle *style : std::as_const(d->sectionStyles)) {
        if (style->name() == name)
            return style;
    }
    return nullptr;
}

KoOdfNotesConfiguration *KoStyleManager::notesConfiguration(KoOdfNotesConfiguration::NoteClass noteClass) const
{
    if (noteClass == KoOdfNotesConfiguration::Endnote) {
        return d->endNotesConfiguration;
    } else if (noteClass == KoOdfNotesConfiguration::Footnote) {
        return d->footNotesConfiguration;
    } else {
        return nullptr;
    }
}

KoOdfBibliographyConfiguration *KoStyleManager::bibliographyConfiguration() const
{
    return d->bibliographyConfiguration;
}

KoCharacterStyle *KoStyleManager::defaultCharacterStyle() const
{
    return d->defaultCharacterStyle;
}

KoParagraphStyle *KoStyleManager::defaultParagraphStyle() const
{
    return d->defaultParagraphStyle;
}

KoListStyle *KoStyleManager::defaultListStyle() const
{
    return d->defaultListStyle;
}

KoListStyle *KoStyleManager::defaultOutlineStyle() const
{
    if (!d->defaultOutlineStyle) {
        d->defaultOutlineStyle = d->defaultListStyle->clone(const_cast<KoStyleManager *>(this));

        QList<int> levels = d->defaultOutlineStyle->listLevels();
        for (int level : std::as_const(levels)) {
            KoListLevelProperties llp = d->defaultOutlineStyle->levelProperties(level);
            llp.setOutlineList(true);
            llp.setDisplayLevel(level);
            llp.setTabStopPosition(0);
            llp.setMargin(0);
            llp.setTextIndent(0);
            d->defaultOutlineStyle->setLevelProperties(llp);
        }
        d->defaultOutlineStyle->setStyleId(d->s_stylesNumber);
        ++d->s_stylesNumber;
    }

    return d->defaultOutlineStyle;
}

void KoStyleManager::setOutlineStyle(KoListStyle *listStyle)
{
    if (d->outlineStyle && d->outlineStyle->parent() == this)
        delete d->outlineStyle;
    listStyle->setParent(this);
    d->outlineStyle = listStyle;
}

KoListStyle *KoStyleManager::outlineStyle() const
{
    return d->outlineStyle;
}

QList<KoCharacterStyle *> KoStyleManager::characterStyles() const
{
    return d->charStyles.values();
}

QList<KoParagraphStyle *> KoStyleManager::paragraphStyles() const
{
    return d->paragStyles.values();
}

QList<KoListStyle *> KoStyleManager::listStyles() const
{
    return d->listStyles.values();
}

QList<KoTableStyle *> KoStyleManager::tableStyles() const
{
    return d->tableStyles.values();
}

QList<KoTableColumnStyle *> KoStyleManager::tableColumnStyles() const
{
    return d->tableColumnStyles.values();
}

QList<KoTableRowStyle *> KoStyleManager::tableRowStyles() const
{
    return d->tableRowStyles.values();
}

QList<KoTableCellStyle *> KoStyleManager::tableCellStyles() const
{
    return d->tableCellStyles.values();
}

QList<KoTextTableTemplate *> KoStyleManager::tableTemplates() const
{
    QList<KoTextTableTemplate *> templates = d->tableTemplates.values();
    std::sort(templates.begin(), templates.end(), [](const KoTextTableTemplate *a, const KoTextTableTemplate *b) {
        return a->name().localeAwareCompare(b->name()) < 0;
    });
    return templates;
}

QList<KoSectionStyle *> KoStyleManager::sectionStyles() const
{
    return d->sectionStyles.values();
}

KoParagraphStyle *KoStyleManager::defaultTableOfContentsEntryStyle(int outlineLevel) const
{
    KoParagraphStyle *style = paragraphStyle(d->defaultToCEntriesStyleId.at(outlineLevel - 1));
    return style;
}

KoParagraphStyle *KoStyleManager::defaultTableOfcontentsTitleStyle() const
{
    return defaultParagraphStyle();
}

KoParagraphStyle *KoStyleManager::defaultBibliographyEntryStyle(const QString &bibType)
{
    KoParagraphStyle *style = paragraphStyle(d->defaultBibEntriesStyleId.at(KoOdfBibliographyConfiguration::bibTypes.indexOf(bibType)));
    return style;
}

KoParagraphStyle *KoStyleManager::defaultBibliographyTitleStyle() const
{
    KoParagraphStyle *style = new KoParagraphStyle();
    style->setName("Bibliography Heading");
    style->setFontPointSize(16);
    return style;
}

void KoStyleManager::addUnusedStyle(KoParagraphStyle *style)
{
    if (d->unusedParagraphStyles.key(style, -1) != -1)
        return;
    style->setParent(this);
    style->setStyleId(d->s_stylesNumber);
    d->unusedParagraphStyles.insert(d->s_stylesNumber, style);

    KoParagraphStyle *root = style;
    while (root->parentStyle()) {
        root = root->parentStyle();
        if (root->styleId() == 0)
            addUnusedStyle(root);
    }
    if (root != d->defaultParagraphStyle && root->parentStyle() == nullptr)
        root->setParentStyle(d->defaultParagraphStyle);
    ++d->s_stylesNumber;
}

void KoStyleManager::moveToUsedStyles(int id)
{
    if (d->paragStyles.contains(id))
        return;

    KoParagraphStyle *style = d->unusedParagraphStyles.value(id);
    d->unusedParagraphStyles.remove(id);

    d->paragStyles.insert(style->styleId(), style);

    if (style->listStyle() && style->listStyle()->styleId() == 0)
        add(style->listStyle());
    KoParagraphStyle *root = style;
    while (root->parentStyle()) {
        root = root->parentStyle();
        if (d->paragStyles.contains(id) == false)
            moveToUsedStyles(root->styleId());
    }

    if (root != d->defaultParagraphStyle && root->parentStyle() == nullptr)
        root->setParentStyle(d->defaultParagraphStyle);

    Q_EMIT paragraphStyleAdded(style);
}

KoParagraphStyle *KoStyleManager::unusedStyle(int id) const
{
    return d->unusedParagraphStyles.value(id);
}

QVector<int> KoStyleManager::usedCharacterStyles() const
{
    return d->m_usedCharacterStyles;
}

QVector<int> KoStyleManager::usedParagraphStyles() const
{
    return d->m_usedParagraphStyles;
}

KoTextTableTemplate *KoStyleManager::tableTemplate(const QString &name) const
{
    for (KoTextTableTemplate *tableTemplate : std::as_const(d->tableTemplates)) {
        if (tableTemplate->name() == name)
            return tableTemplate;
    }
    return nullptr;
}

KoTextTableTemplate *KoStyleManager::tableTemplate(int id) const
{
    return d->tableTemplates.value(id, 0);
}
