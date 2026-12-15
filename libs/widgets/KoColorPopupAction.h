/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2007 C. Boemann <cbo@boemann.dk>
 * SPDX-FileCopyrightText: 2007 Fredy Yanardi <fyanardi@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef KOCOLORPOPUPACTION_H
#define KOCOLORPOPUPACTION_H

#include <QAction>

#include "kowidgets_export.h"

#include <QColor>

/**
 * KoColorPopupAction makes use of KoColorSetWidget to show a widget for for choosing a color (colormanaged via pigment).
 * @see KoColorPopupAction
 */

class KOWIDGETS_EXPORT KoColorPopupAction : public QAction
{
    Q_OBJECT

public:
    /**
     * Constructs a KoColorPopupAction with the specified parent.
     *
     * @param parent The parent for this action.
     */
    explicit KoColorPopupAction(QObject *parent = nullptr);

    /**
     * Destructor
     */
    ~KoColorPopupAction() override;

    /// Returns the current color
    QColor currentColor() const;

public Q_SLOTS:
    /// Sets a new color to be displayed
    void setCurrentColor(const QColor &color);

    /// update the icon - only needed if you resize the iconsize in the widget that shows the action
    void updateIcon();

Q_SIGNALS:
    /**
     * Emitted every time the color changes (by calling setColor() or
     * by user interaction.
     * @param color the new color
     */
    void colorChanged(const QColor &color);

private Q_SLOTS:
    void emitColorChanged();
    void colorWasSelected(const QColor &color, bool final);
    void colorWasEdited(const QColor &color);
    void opacityWasChanged(int opacity);
    void slotTriggered(bool);

private:
    class KoColorPopupActionPrivate;
    KoColorPopupActionPrivate *const d;
};

#endif
