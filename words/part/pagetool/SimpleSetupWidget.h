// SPDX-FileCopyrightText: 2011 Jignesh Kakadiya <jigneshhk1992@gmail.com>
// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef SIMPLESETUPWIDGET_H
#define SIMPLESETUPWIDGET_H

#include <KoText.h>
#include <QPointer>
#include <QWidget>

#include <array>

class KWView;
class KoAspectButton;
class KoFillConfigWidget;
class KoPagePreviewWidget;
class KoShapeBackground;
class KoUnitDoubleSpinBox;
class QComboBox;
class QLabel;
class QSpinBox;
class QLineEdit;
class QPushButton;
class QAction;
struct KoColumns;
struct KoPageLayout;

class SimpleSetupWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SimpleSetupWidget(KWView *view, QWidget *parent = nullptr);
    ~SimpleSetupWidget() override;
    QList<QPointer<QWidget>> sections() const;

private:
    void updatePage();
    void resizePage(KoUnitDoubleSpinBox *field);
    void changePaper();
    void changeMargin(std::size_t index);
    void changeColumns();
    void changeDirection();
    void changeBackground(const QSharedPointer<KoShapeBackground> &background);
    void updateStyleActions();
    void applyStyle();
    void cloneStyle();
    void removeStyle();
    void applyLayout(const KoPageLayout &layout, const KoColumns &columns, KoText::Direction direction);

    KWView *m_view;
    QList<QPointer<QWidget>> m_sections;
    QAction *m_pageLayoutAction;
    KoPagePreviewWidget *m_preview;
    KoFillConfigWidget *m_fill;
    KoUnitDoubleSpinBox *m_width;
    KoUnitDoubleSpinBox *m_height;
    KoAspectButton *m_aspect;
    QSizeF m_displayedSize;
    QComboBox *m_paperSize;
    QComboBox *m_orientation;
    QComboBox *m_unit;
    QComboBox *m_direction;
    QLabel *m_leadingMarginLabel;
    QLabel *m_trailingMarginLabel;
    std::array<KoUnitDoubleSpinBox *, 4> m_margins;
    std::array<qreal, 4> m_displayedMargins{};
    QSpinBox *m_columns;
    KoUnitDoubleSpinBox *m_columnGap;
    qreal m_displayedColumnGap = 0;
    QComboBox *m_style;
    QPushButton *m_applyStyle;
    QLineEdit *m_styleName;
    QPushButton *m_cloneStyle;
    QPushButton *m_removeStyle;
    QString m_activeStyleName;
};

#endif // SIMPLESETUPWIDGET_H
