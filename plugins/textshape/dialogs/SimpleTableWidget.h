/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2010 C. Boemann <cbo@boemann.dk>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#ifndef SIMPLETABLEWIDGET_H
#define SIMPLETABLEWIDGET_H

#include <KoBorder.h>
#include <KoListStyle.h>
#include <ui_SimpleTableWidget.h>

#include <QTextBlock>
#include <QWidget>
#include <memory>
#include <vector>

class TextTool;
class KoStyleManager;
class KoTableCellStyle;
#include <QColor>

class SimpleTableWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SimpleTableWidget(TextTool *tool, QWidget *parent = nullptr);
    ~SimpleTableWidget() override;

public Q_SLOTS:
    void setStyleManager(KoStyleManager *sm);
    void emitTableBorderDataUpdated(int i = 0);
    void restartPainting();
    void setBorderColor(const QColor &);

Q_SIGNALS:
    void doneWithFocus();
    void tableBorderDataUpdated(const KoBorder::BorderData &);

private:
    void fillBorderButton(const QColor &color);

    Ui::SimpleTableWidget widget;
    KoStyleManager *m_styleManager;
    bool m_blockSignals;
    bool m_comboboxHasBidiItems;
    QTextBlock m_currentBlock;
    TextTool *m_tool;
    std::vector<std::unique_ptr<KoTableCellStyle>> m_cellStyles;
    int m_lastStyleEmitted;
};

#endif
