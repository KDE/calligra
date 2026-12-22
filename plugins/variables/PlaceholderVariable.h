/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <KoVariable.h>

class KoProperties;

/// A text:placeholder field: shaded prompt text that is selected as a whole on click.
class PlaceholderVariable : public KoVariable
{
    Q_OBJECT
public:
    enum PlaceholderType {
        Text,
        TextBox,
        Image,
        Table,
        Object,
    };

    PlaceholderVariable();

    void readProperties(const KoProperties *props);
    bool isPlaceholder() const override;
    QString toolTip() const override;
    QWidget *createOptionsWidget() override;
    void saveOdf(KoShapeSavingContext &context) override;
    bool loadOdf(const KoXmlElement &element, KoShapeLoadingContext &context) override;

protected:
    void paint(QPainter &painter,
               QPaintDevice *pd,
               const QTextDocument *document,
               const QRectF &rect,
               const QTextInlineObject &object,
               int posInDocument,
               const QTextCharFormat &format) override;

private:
    PlaceholderType m_type = Text;
    QString m_description;
};
