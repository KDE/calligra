/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2014 Dan Leinir Turthra Jensen <admin@leinir.dk>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "TemplatesModel.h"

#include <KIconLoader>
#include <KWDocument.h>
#include <KoTemplate.h>
#include <KoTemplateGroup.h>
#include <KoTemplateTree.h>
#include <part/KPrDocument.h>

#include <QDir>

using namespace Qt::StringLiterals;

namespace
{
QUrl thumbnailUrl(const KoTemplate *tmplate)
{
    QString picture = tmplate->thumbnail().isEmpty() ? tmplate->picture() : tmplate->thumbnail();
    if (picture.isEmpty()) {
        return {};
    }
    if (picture.startsWith(u':')) {
        return QUrl(u"qrc"_s + picture);
    }
    // Older templates name an icon from the theme instead of a file.
    if (!QDir::isAbsolutePath(picture)) {
        picture = KIconLoader::global()->iconPath(picture, KIconLoader::Desktop, true);
    }
    return picture.isEmpty() ? QUrl() : QUrl::fromLocalFile(picture);
}
}

TemplatesModel::TemplatesModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

QHash<int, QByteArray> TemplatesModel::roleNames() const
{
    return {
        {TitleRole, "text"},
        {DescriptionRole, "description"},
        {ColorRole, "color"},
        {ThumbnailRole, "thumbnail"},
        {UrlRole, "url"},
    };
}

QVariant TemplatesModel::data(const QModelIndex &index, int role) const
{
    Q_ASSERT(checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid));

    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case TitleRole:
        return entry.title;
    case DescriptionRole:
        return entry.description;
    case ColorRole:
        return entry.color;
    case ThumbnailRole:
        return entry.thumbnail;
    case UrlRole:
        return entry.url;
    default:
        return {};
    }
}

int TemplatesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.count();
}

QString TemplatesModel::templateType() const
{
    return m_templateType;
}

void TemplatesModel::setTemplateType(const QString &newType)
{
    if (m_templateType == newType) {
        return;
    }
    m_templateType = newType;
    Q_EMIT templateTypeChanged();

    beginResetModel();
    refresh();
    endResetModel();
}

void TemplatesModel::refresh()
{
    m_entries.clear();

    QString templatesPath;
    if (m_templateType == WORDS_MIME_TYPE) {
        templatesPath = u"calligrawords/templates/"_s;
    } else if (m_templateType == STAGE_MIME_TYPE) {
        templatesPath = u"calligrastage/templates/"_s;
    } else if (m_templateType == "application/vnd.oasis.opendocument.spreadsheet"_L1) {
        templatesPath = u"calligrasheets/templates/"_s;
    } else {
        return;
    }

    const KoTemplateTree tree(templatesPath, true);
    const auto groups = tree.groups();
    for (const bool wide : {true, false}) {
        for (const KoTemplateGroup *group : groups) {
            const auto templates = group->templates();
            for (const KoTemplate *tmplate : templates) {
                if (tmplate->wide() != wide) {
                    continue;
                }
                m_entries.append({
                    .title = tmplate->name(),
                    .description = tmplate->description(),
                    .color = tmplate->color(),
                    .thumbnail = thumbnailUrl(tmplate),
                    .url = tmplate->file(),
                });
            }
        }
    }
}
