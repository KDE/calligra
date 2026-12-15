/* This file is part of the KDE project
   SPDX-FileCopyrightText: 2006 Sven Langkamp <sven.langkamp@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KO_COLORSLIDER_H
#define KO_COLORSLIDER_H

#include "kowidgets_export.h"
#include <kselector.h>

#include <QColor>

class KOWIDGETS_EXPORT KoColorSlider : public KSelector
{
    Q_OBJECT
public:
    explicit KoColorSlider(QWidget *parent = nullptr);
    explicit KoColorSlider(Qt::Orientation orientation, QWidget *parent = nullptr);
    ~KoColorSlider() override;

public:
    void setColors(const QColor &minColor, const QColor &maxColor);
    /**
     * Return the current color
     */
    QColor currentColor() const;

protected:
    void drawContents(QPainter *) override;
    void drawArrow(QPainter *painter, const QPoint &pos) override;

protected:
    struct Private;
    Private *const d;
};

#endif
