/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <qqmlregistration.h>

class KoTextEditor;

/**
 * Formatting at the text cursor, and actions to change it.
 */
class TextFormat : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject *textEditor READ textEditor WRITE setTextEditor NOTIFY textEditorChanged)
    Q_PROPERTY(bool bold READ bold WRITE setBold NOTIFY formatChanged)
    Q_PROPERTY(bool italic READ italic WRITE setItalic NOTIFY formatChanged)
    Q_PROPERTY(bool underline READ underline WRITE setUnderline NOTIFY formatChanged)
    Q_PROPERTY(bool strikeOut READ strikeOut WRITE setStrikeOut NOTIFY formatChanged)
    Q_PROPERTY(Alignment alignment READ alignment WRITE setAlignment NOTIFY formatChanged)
    Q_PROPERTY(bool bulletList READ bulletList WRITE setBulletList NOTIFY formatChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily NOTIFY formatChanged)
    Q_PROPERTY(qreal fontSize READ fontSize NOTIFY formatChanged)

public:
    enum Alignment {
        AlignLeft,
        AlignCenter,
        AlignRight,
        AlignJustify,
    };
    Q_ENUM(Alignment)

    explicit TextFormat(QObject *parent = nullptr);
    ~TextFormat() override;

    QObject *textEditor() const;
    void setTextEditor(QObject *textEditor);

    bool bold() const;
    void setBold(bool bold);

    bool italic() const;
    void setItalic(bool italic);

    bool underline() const;
    void setUnderline(bool underline);

    bool strikeOut() const;
    void setStrikeOut(bool strikeOut);

    Alignment alignment() const;
    void setAlignment(Alignment alignment);

    bool bulletList() const;
    void setBulletList(bool bulletList);

    QString fontFamily() const;
    qreal fontSize() const;

Q_SIGNALS:
    void textEditorChanged();
    void formatChanged();

private:
    QPointer<KoTextEditor> m_textEditor;
};
