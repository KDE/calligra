/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "TextFormat.h"

#include <QBrush>
#include <QTextBlock>
#include <QTextLayout>
#include <QTextList>

#include <KoCharacterStyle.h>
#include <KoListLevelProperties.h>
#include <KoListStyle.h>
#include <KoTextEditor.h>

TextFormat::TextFormat(QObject *parent)
    : QObject(parent)
{
}

TextFormat::~TextFormat() = default;

QObject *TextFormat::textEditor() const
{
    return m_textEditor;
}

void TextFormat::setTextEditor(QObject *textEditor)
{
    auto editor = qobject_cast<KoTextEditor *>(textEditor);
    if (m_textEditor == editor) {
        return;
    }

    if (m_textEditor) {
        disconnect(m_textEditor, nullptr, this, nullptr);
    }
    m_textEditor = editor;
    if (m_textEditor) {
        connect(m_textEditor, &KoTextEditor::cursorPositionChanged, this, &TextFormat::formatChanged);
        connect(m_textEditor, &KoTextEditor::textFormatChanged, this, &TextFormat::formatChanged);
    }

    Q_EMIT textEditorChanged();
    Q_EMIT formatChanged();
}

bool TextFormat::bold() const
{
    return m_textEditor && m_textEditor->charFormat().fontWeight() > QFont::Normal;
}

void TextFormat::setBold(bool bold)
{
    if (m_textEditor) {
        m_textEditor->bold(bold);
        Q_EMIT formatChanged();
    }
}

bool TextFormat::italic() const
{
    return m_textEditor && m_textEditor->charFormat().fontItalic();
}

void TextFormat::setItalic(bool italic)
{
    if (m_textEditor) {
        m_textEditor->italic(italic);
        Q_EMIT formatChanged();
    }
}

bool TextFormat::underline() const
{
    return m_textEditor && m_textEditor->charFormat().intProperty(KoCharacterStyle::UnderlineType) != KoCharacterStyle::NoLineType;
}

void TextFormat::setUnderline(bool underline)
{
    if (m_textEditor) {
        m_textEditor->underline(underline);
        Q_EMIT formatChanged();
    }
}

bool TextFormat::strikeOut() const
{
    return m_textEditor && m_textEditor->charFormat().intProperty(KoCharacterStyle::StrikeOutType) != KoCharacterStyle::NoLineType;
}

void TextFormat::setStrikeOut(bool strikeOut)
{
    if (m_textEditor) {
        m_textEditor->strikeOut(strikeOut);
        Q_EMIT formatChanged();
    }
}

TextFormat::Alignment TextFormat::alignment() const
{
    if (!m_textEditor) {
        return AlignLeft;
    }

    const Qt::Alignment alignment = m_textEditor->blockFormat().alignment();
    if (alignment & Qt::AlignJustify) {
        return AlignJustify;
    }
    if (alignment & Qt::AlignHCenter) {
        return AlignCenter;
    }
    if (alignment & Qt::AlignAbsolute) {
        return (alignment & Qt::AlignRight) ? AlignRight : AlignLeft;
    }

    // Leading and trailing depend on the text direction
    const QTextLayout *layout = m_textEditor->block().layout();
    const bool rightToLeft = layout && layout->textOption().textDirection() == Qt::RightToLeft;
    const bool trailing = alignment & Qt::AlignTrailing;
    return (trailing != rightToLeft) ? AlignRight : AlignLeft;
}

void TextFormat::setAlignment(Alignment alignment)
{
    if (!m_textEditor) {
        return;
    }

    switch (alignment) {
    case AlignLeft:
        m_textEditor->setHorizontalTextAlignment(Qt::AlignLeft | Qt::AlignAbsolute);
        break;
    case AlignCenter:
        m_textEditor->setHorizontalTextAlignment(Qt::AlignHCenter);
        break;
    case AlignRight:
        m_textEditor->setHorizontalTextAlignment(Qt::AlignRight | Qt::AlignAbsolute);
        break;
    case AlignJustify:
        m_textEditor->setHorizontalTextAlignment(Qt::AlignJustify);
        break;
    }
    Q_EMIT formatChanged();
}

TextFormat::ListStyle TextFormat::listStyle() const
{
    auto *list = m_textEditor ? m_textEditor->block().textList() : nullptr;
    if (!list) {
        return NoList;
    }

    const auto properties = KoListLevelProperties::fromTextList(list);
    if (properties.labelType() == KoListStyle::BulletCharLabelType) {
        switch (properties.bulletCharacter().unicode()) {
        case 0x2022:
            return BulletList;
        case '-':
            return DashList;
        }
    } else if (properties.labelType() == KoListStyle::NumberLabelType) {
        switch (properties.numberFormat()) {
        case KoOdfNumberDefinition::Numeric:
            return NumberedList;
        case KoOdfNumberDefinition::AlphabeticUpperCase:
            return LetteredList;
        default:
            break;
        }
    }
    return OtherList;
}

void TextFormat::setListStyle(ListStyle style)
{
    if (!m_textEditor || style == OtherList || (!m_textEditor->hasSelection() && style == listStyle())) {
        return;
    }

    KoListLevelProperties properties;
    properties.setLevel(0); // Keep the existing level, or start at level one for plain paragraphs.
    switch (style) {
    case NoList:
        properties.setLabelType(KoListStyle::None);
        break;
    case BulletList:
    case DashList:
        properties.setLabelType(KoListStyle::BulletCharLabelType);
        properties.setBulletCharacter(QChar(style == BulletList ? 0x2022 : '-'));
        break;
    case NumberedList:
    case LetteredList:
        properties.setLabelType(KoListStyle::NumberLabelType);
        properties.setNumberFormat(style == NumberedList ? KoOdfNumberDefinition::Numeric : KoOdfNumberDefinition::AlphabeticUpperCase);
        properties.setListItemSuffix(QStringLiteral("."));
        break;
    case OtherList:
        return;
    }

    m_textEditor->setListProperties(properties, KoTextEditor::DontUnsetIfSame);
    Q_EMIT formatChanged();
}

bool TextFormat::bulletList() const
{
    return m_textEditor && m_textEditor->block().textList();
}

void TextFormat::setBulletList(bool bulletList)
{
    if (!m_textEditor || bulletList == this->bulletList()) {
        return;
    }

    KoListLevelProperties llp;
    if (bulletList) {
        llp.setLevel(1);
        llp.setLabelType(KoListStyle::BulletCharLabelType);
        llp.setBulletCharacter(QChar(0x2022));
        m_textEditor->setListProperties(llp, KoTextEditor::AutoListStyle | KoTextEditor::MergeWithAdjacentList);
    } else {
        llp.setLevel(0);
        llp.setLabelType(KoListStyle::None);
        m_textEditor->setListProperties(llp);
    }
    Q_EMIT formatChanged();
}

QString TextFormat::fontFamily() const
{
    if (!m_textEditor) {
        return {};
    }
    return m_textEditor->charFormat().fontFamilies().toStringList().value(0);
}

qreal TextFormat::fontSize() const
{
    return m_textEditor ? m_textEditor->charFormat().font().pointSizeF() : 0;
}

void TextFormat::setFontFamily(const QString &fontFamily)
{
    if (m_textEditor && !fontFamily.isEmpty() && fontFamily != this->fontFamily()) {
        m_textEditor->setFontFamily(fontFamily);
        Q_EMIT formatChanged();
    }
}

void TextFormat::setFontSize(qreal fontSize)
{
    if (m_textEditor && fontSize > 0 && !qFuzzyCompare(fontSize, this->fontSize())) {
        m_textEditor->setFontSize(fontSize);
        Q_EMIT formatChanged();
    }
}

QColor TextFormat::textColor() const
{
    const QBrush brush = m_textEditor ? m_textEditor->charFormat().foreground() : QBrush();
    return brush.style() == Qt::NoBrush ? QColor(Qt::black) : brush.color();
}

void TextFormat::setTextColor(const QColor &color)
{
    if (m_textEditor && color.isValid() && color != textColor()) {
        m_textEditor->setTextColor(color);
        Q_EMIT formatChanged();
    }
}

QColor TextFormat::highlightColor() const
{
    const QBrush brush = m_textEditor ? m_textEditor->charFormat().background() : QBrush();
    return brush.style() == Qt::NoBrush ? QColor(Qt::transparent) : brush.color();
}

void TextFormat::setHighlightColor(const QColor &color)
{
    if (m_textEditor && color.isValid() && color != highlightColor()) {
        m_textEditor->setTextBackgroundColor(color);
        Q_EMIT formatChanged();
    }
}

void TextFormat::increaseIndent()
{
    if (m_textEditor) {
        m_textEditor->increaseIndent();
        Q_EMIT formatChanged();
    }
}

void TextFormat::decreaseIndent()
{
    if (m_textEditor) {
        m_textEditor->decreaseIndent();
        Q_EMIT formatChanged();
    }
}
