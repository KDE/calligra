/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef TEMPLATESMODEL_H
#define TEMPLATESMODEL_H

#include <QAbstractListModel>
#include <QUrl>
#include <qqmlregistration.h>

/// The templates for one document type, wide ones first.
class TemplatesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString templateType READ templateType WRITE setTemplateType NOTIFY templateTypeChanged)
public:
    enum TemplateRoles {
        TitleRole = Qt::UserRole + 1,
        DescriptionRole,
        ColorRole,
        ThumbnailRole,
        UrlRole,
    };
    explicit TemplatesModel(QObject *parent = nullptr);

    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex &index, int role) const override;
    int rowCount(const QModelIndex &parent) const override;

    QString templateType() const;
    void setTemplateType(const QString &newType);

Q_SIGNALS:
    void templateTypeChanged();

private:
    struct Entry {
        QString title;
        QString description;
        QString color;
        QUrl thumbnail;
        QString url;
    };

    void refresh();

    QString m_templateType;
    QList<Entry> m_entries;
};

#endif // TEMPLATESMODEL_H
