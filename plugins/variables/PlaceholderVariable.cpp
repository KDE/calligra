// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#include "PlaceholderVariable.h"

#include <KoProperties.h>
#include <KoShapeSavingContext.h>
#include <KoXmlNS.h>
#include <KoXmlReader.h>
#include <KoXmlWriter.h>

#include <KLocalizedString>

#include <QComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPaintDevice>
#include <QPainter>

using namespace Qt::StringLiterals;

namespace
{
struct TypeName {
    PlaceholderVariable::PlaceholderType type;
    const char *name;
};

constexpr TypeName typeNames[] = {
    {PlaceholderVariable::Text, "text"},
    {PlaceholderVariable::TextBox, "text-box"},
    {PlaceholderVariable::Image, "image"},
    {PlaceholderVariable::Table, "table"},
    {PlaceholderVariable::Object, "object"},
};
}

PlaceholderVariable::PlaceholderVariable()
    : KoVariable(false)
{
}

void PlaceholderVariable::readProperties(const KoProperties *props)
{
    setValue(props->stringProperty("text"));
    m_type = static_cast<PlaceholderType>(props->intProperty("type", Text));
    m_description = props->stringProperty("description");
}

bool PlaceholderVariable::isPlaceholder() const
{
    return true;
}

QString PlaceholderVariable::toolTip() const
{
    return m_description;
}

void PlaceholderVariable::paint(QPainter &painter,
                                QPaintDevice *pd,
                                const QTextDocument *document,
                                const QRectF &rect,
                                const QTextInlineObject &object,
                                int posInDocument,
                                const QTextCharFormat &format)
{
    // Shade the field on screen so it reads as a placeholder, but keep printouts clean.
    if (!painter.device() || painter.device()->devType() != QInternal::Printer) {
        painter.save();
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(128, 128, 128, 60));
        painter.drawRect(rect);
        painter.restore();
    }
    KoVariable::paint(painter, pd, document, rect, object, posInDocument, format);
}

QWidget *PlaceholderVariable::createOptionsWidget()
{
    auto widget = new QWidget();
    auto layout = new QFormLayout(widget);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    widget->setMinimumWidth(widget->fontMetrics().averageCharWidth() * 50);

    auto textEdit = new QLineEdit(value(), widget);
    layout->addRow(i18nc("@label:textbox Text shown by a placeholder field", "Text:"), textEdit);

    auto typeCombo = new QComboBox(widget);
    typeCombo->addItem(i18nc("@item:inlistbox Placeholder content type", "Text"), Text);
    typeCombo->addItem(i18nc("@item:inlistbox Placeholder content type", "Text box"), TextBox);
    typeCombo->addItem(i18nc("@item:inlistbox Placeholder content type", "Image"), Image);
    typeCombo->addItem(i18nc("@item:inlistbox Placeholder content type", "Table"), Table);
    typeCombo->addItem(i18nc("@item:inlistbox Placeholder content type", "Object"), Object);
    typeCombo->setCurrentIndex(typeCombo->findData(m_type));
    layout->addRow(i18nc("@label:listbox", "Type:"), typeCombo);

    auto descriptionEdit = new QLineEdit(m_description, widget);
    descriptionEdit->setPlaceholderText(i18nc("@info:placeholder", "Hint telling what to enter here"));
    layout->addRow(i18nc("@label:textbox Hint shown for a placeholder field", "Description:"), descriptionEdit);

    connect(textEdit, &QLineEdit::textChanged, this, &PlaceholderVariable::setValue);
    connect(typeCombo, &QComboBox::currentIndexChanged, this, [this, typeCombo] {
        m_type = static_cast<PlaceholderType>(typeCombo->currentData().toInt());
    });
    connect(descriptionEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_description = text;
    });

    return widget;
}

void PlaceholderVariable::saveOdf(KoShapeSavingContext &context)
{
    KoXmlWriter *writer = &context.xmlWriter();
    writer->startElement("text:placeholder", false);
    for (const auto &entry : typeNames) {
        if (entry.type == m_type) {
            writer->addAttribute("text:placeholder-type", entry.name);
            break;
        }
    }
    if (!m_description.isEmpty()) {
        writer->addAttribute("text:description", m_description);
    }
    writer->addTextNode(value());
    writer->endElement(); // text:placeholder
}

bool PlaceholderVariable::loadOdf(const KoXmlElement &element, KoShapeLoadingContext &context)
{
    Q_UNUSED(context);

    const QString type = element.attributeNS(KoXmlNS::text, u"placeholder-type"_s);
    m_type = Text;
    for (const auto &entry : typeNames) {
        if (type == QLatin1StringView(entry.name)) {
            m_type = entry.type;
            break;
        }
    }
    m_description = element.attributeNS(KoXmlNS::text, u"description"_s);

    // LibreOffice wraps the placeholder text in angle brackets.
    QString text = element.text();
    if (text.size() >= 2 && text.startsWith(u'<') && text.endsWith(u'>')) {
        text = text.mid(1, text.size() - 2);
    }
    setValue(text);
    return true;
}
