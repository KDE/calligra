/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2012 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "Settings.h"

#include <QQmlEngine>

#include "DocumentListModel.h"
#include "DocumentManager.h"

#include <QApplication>
#include <QMimeDatabase>
#include <QMimeType>
#include <QUrl>
#include <QUrlQuery>

// #include <qtquick/CQTextDocumentCanvas.h>
#include <KoDocumentEntry.h>
#include <part/KWDocument.h>
#include <stage/part/KPrDocument.h>

class Settings::Private
{
public:
    Private()
        : temporaryFile(false)
    {
    }

    bool temporaryFile;
};

Settings::Settings(QObject *parent)
    : QObject(parent)
    , d(new Private)
{
}

Settings::~Settings()
{
    delete d;
}

bool Settings::isTemporaryFile() const
{
    return d->temporaryFile;
}

void Settings::setTemporaryFile(bool temp)
{
    if (temp != d->temporaryFile) {
        d->temporaryFile = temp;
        emit temporaryFileChanged();
    }
}

int Settings::mimeTypeToDocumentClass(QString mimeType) const
{
    DocumentListModel::DocumentType documentClass = DocumentListModel::UnknownType;
    if (mimeType == QLatin1String("application/vnd.oasis.opendocument.text") || mimeType == QLatin1String("application/msword")
        || mimeType == QLatin1String("application/rtf") || mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.wordprocessingml.document")
        || mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.wordprocessingml.template")
        || mimeType == QLatin1String("application/vnd.ms-word.document.macroEnabled.12")
        || mimeType == QLatin1String("application/vnd.ms-word.template.macroEnabled.12")) {
        documentClass = DocumentListModel::TextDocumentType;
    } else if (mimeType == QLatin1String("application/vnd.oasis.opendocument.presentation") || mimeType == QLatin1String("application/vnd.ms-powerpoint")
               || mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.presentationml.presentation")
               || mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.presentationml.template")
               || mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.presentationml.slideshow")
               || mimeType == QLatin1String("application/vnd.ms-powerpoint.presentation.macroEnabled.12")
               || mimeType == QLatin1String("application/vnd.ms-powerpoint.template.macroEnabled.12")
               || mimeType == QLatin1String("application/vnd.ms-powerpoint.slideshow.macroEnabled.12")) {
        documentClass = DocumentListModel::PresentationType;
    }
    //     else
    //     if(mimeType == QLatin1String("application/vnd.oasis.opendocument.spreadsheet") ||
    //        mimeType == QLatin1String("application/vnd.ms-excel") ||
    //        mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet") ||
    //        mimeType == QLatin1String("application/vnd.openxmlformats-officedocument.spreadsheetml.template") ||
    //        mimeType == QLatin1String("application/vnd.ms-excel.sheet.macroEnabled") ||
    //        mimeType == QLatin1String("application/vnd.ms-excel.sheet.macroEnabled.12") ||
    //        mimeType == QLatin1String("application/vnd.ms-excel.template.macroEnabled.12") )
    //     {
    //         documentClass = DocumentListModel::SpreadSheetType;
    //     }
    return documentClass;
}

Settings *Settings::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    Q_UNUSED(qmlEngine)
    Q_UNUSED(jsEngine)
    auto instance = DocumentManager::instance()->settingsManager();
    QQmlEngine::setObjectOwnership(instance, QQmlEngine::CppOwnership);
    return instance;
}

QString Settings::wordsMimeType() const
{
    return QStringLiteral(WORDS_MIME_TYPE);
}

QString Settings::stageMimeType() const
{
    return QStringLiteral(STAGE_MIME_TYPE);
}
