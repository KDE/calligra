// SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
// SPDX-License-Identifier: LGPL-2.0-or-later

#pragma once

#include <QWidget>

class KoStyleManager;
class KoTextTableTemplate;
class QCheckBox;
class QListWidget;
class QListWidgetItem;
class TableTool;

/// Table template of the table under the cursor and which of its parts are used.
class TableStyleWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TableStyleWidget(TableTool *tool, QWidget *parent = nullptr);

Q_SIGNALS:
    void doneWithFocus();

private:
    void updateFromTable();
    void applyStyle(QListWidgetItem *item);
    void applyOption(int property, bool enabled);
    KoStyleManager *documentStyleManager() const;

    TableTool *const m_tool;
    /// The built-in templates, copied into the document when used.
    KoStyleManager *const m_builtIns;
    QList<KoTextTableTemplate *> m_builtInOrder;
    QListWidget *m_style;
    QList<QPair<int, QCheckBox *>> m_options;
    bool m_updating = false;
};
