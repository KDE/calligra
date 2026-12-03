/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "TextFormat.h"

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
    // KoCharacterStyle uses the Qt 5 property, which QTextCharFormat::font() ignores
    const QTextCharFormat format = m_textEditor->charFormat();
    const QString family = format.stringProperty(QTextFormat::FontFamily);
    return family.isEmpty() ? format.fontFamilies().toStringList().value(0) : family;
}

qreal TextFormat::fontSize() const
{
    return m_textEditor ? m_textEditor->charFormat().font().pointSizeF() : 0;
}
