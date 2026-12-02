/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2012 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QString>
#include <QStringList>

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <KoGlobal.h>

#include "DocumentManager.h"
#include "RecentFileManager.h"
#include "RecentImageImageProvider.h"

#include <calligra-version.h>

int main(int argc, char **argv)
{
    // Calligra.View paints the document in QQuickPaintedItem::paint(), which the threaded
    // render loop calls from the render thread. Calligra's painting code isn't thread safe
    // (e.g. QPixmapCache only works on the GUI thread), so render on the GUI thread.
    if (qEnvironmentVariableIsEmpty("QSG_RENDER_LOOP")) {
        qputenv("QSG_RENDER_LOOP", "basic");
    }

    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("calligragemini");

    // Default to org.kde.desktop style unless the user forces another style
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    KAboutData aboutData(QStringLiteral("calligragemini"),
                         i18n("Calligra Gemini"),
                         QStringLiteral(CALLIGRA_VERSION_STRING),
                         i18n("Calligra Gemini: Writing and Presenting at Home and on the Go"),
                         KAboutLicense::GPL,
                         i18n("(c) 1999-%1 The Calligra team and KO GmbH.\n", QString::number(CALLIGRA_YEAR)),
                         QString(),
                         QStringLiteral("https://www.calligra.org"),
                         QStringLiteral("submit@bugs.kde.org"));
    aboutData.setDesktopFileName(QStringLiteral("org.kde.calligra.gemini"));
    KAboutData::setApplicationData(aboutData);

    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("calligragemini")));

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);
    parser.addPositionalArgument(QStringLiteral("[file(s)]"), i18n("Document to open"));
    parser.process(app);
    aboutData.processCommandLine(&parser);

    QStringList fileNames;
    const QStringList positionalArguments = parser.positionalArguments();
    for (const QString &fileName : positionalArguments) {
        if (QFile::exists(fileName)) {
            fileNames << QDir::current().absoluteFilePath(fileName);
        }
    }

#ifdef Q_OS_WIN
    QDir appdir(app.applicationDirPath());
    appdir.cdUp();

    QString envStringSet;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    if (!env.contains("XDG_DATA_DIRS")) {
        _putenv_s("XDG_DATA_DIRS", QString(appdir.absolutePath() + "/bin/data").toLocal8Bit());
        envStringSet.append("XDG_DATA_DIRS ");
    }
    _putenv_s("PATH",
              QString(appdir.absolutePath() + "/bin" + ";" + appdir.absolutePath() + "/lib" + ";" + appdir.absolutePath() + "/lib" + "/kde4" + ";"
                      + appdir.absolutePath())
                  .toLocal8Bit());

    if (envStringSet.length() > 0) {
        qDebug() << envStringSet << "were set from main, restarting application in new environment!";
        // Pass all the arguments along, but don't include the application name...
        QStringList allArguments;
        for (int i = 0; i < argc; i++) {
            allArguments << argv[i];
        }
        QProcess::startDetached(app.applicationFilePath(), allArguments.mid(1));
        exit(0);
    }

    app.addLibraryPath(appdir.absolutePath());
    app.addLibraryPath(appdir.absolutePath() + "/bin");
    app.addLibraryPath(appdir.absolutePath() + "/lib");
#endif

    // Initialize all Calligra directories etc.
    KoGlobal::initialize();

    for (const QString &fileName : std::as_const(fileNames)) {
        DocumentManager::instance()->recentFileManager()->addRecent(fileName);
    }

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    engine.addImageProvider(QStringLiteral("recentimage"), new RecentImageImageProvider);
    engine.loadFromModule("org.kde.calligra.gemini", u"WelcomePage");

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    if (!fileNames.isEmpty()) {
        QMetaObject::invokeMethod(engine.rootObjects().constFirst(), "openFile", Q_ARG(QString, fileNames.constFirst()));
    }

    return app.exec();
}
