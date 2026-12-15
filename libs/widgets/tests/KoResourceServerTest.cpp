/*
 *  SPDX-FileCopyrightText: 2026 Carl Schwan <carl@carlschwan.eu>
 *
 *  SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include <QDir>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <KoColorSet.h>
#include <KoResourceModel.h>
#include <KoResourcePaths.h>
#include <KoResourceServer.h>

#include <memory>

using PaletteServer = KoResourceServerSimpleConstruction<KoColorSet>;

static const QString s_type = QStringLiteral("test_palettes");

class KoResourceServerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void testLoad();
    void testAddedResourcePersists();
    void testRemoveBlacklists();
    void testImport();
    void testModel();

private:
    static void writePalette(const QString &path, const QString &name, const QString &color);
    static std::unique_ptr<PaletteServer> createServer();

    QTemporaryDir m_systemDir;
};

void KoResourceServerTest::writePalette(const QString &path, const QString &name, const QString &color)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QStringLiteral("GIMP Palette\nName: %1\nColumns: 0\n#\n%2\tColor\n").arg(name, color).toUtf8());
}

std::unique_ptr<PaletteServer> KoResourceServerTest::createServer()
{
    auto server = std::make_unique<PaletteServer>(s_type, QStringLiteral("*.gpl"));
    server->loadResources();
    return server;
}

void KoResourceServerTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_systemDir.isValid());
    KoResourcePaths::addResourceType(s_type.toLatin1(), "data", QStringLiteral("calligra/test-palettes/"));
    KoResourcePaths::addResourceDir(s_type.toLatin1(), m_systemDir.path());
}

void KoResourceServerTest::init()
{
    // Start each test from two system palettes and an empty user directory
    QDir(m_systemDir.path()).removeRecursively();
    QDir().mkpath(m_systemDir.path());
    writePalette(m_systemDir.filePath(QStringLiteral("b.gpl")), QStringLiteral("Beta"), QStringLiteral("0 0 255"));
    writePalette(m_systemDir.filePath(QStringLiteral("a.gpl")), QStringLiteral("Alpha"), QStringLiteral("255 0 0"));

    const QString saveLocation = KoResourcePaths::saveLocation(s_type.toLatin1());
    QVERIFY(saveLocation.endsWith(QLatin1String("calligra/test-palettes/")));
    QDir(saveLocation).removeRecursively();
    QFile::remove(KoResourcePaths::locateLocal("data", QStringLiteral("calligra/") + s_type + QStringLiteral(".blacklist")));
}

void KoResourceServerTest::testLoad()
{
    auto server = createServer();

    const QList<KoColorSet *> palettes = server->resources();
    QCOMPARE(palettes.size(), 2);
    QCOMPARE(palettes.at(0)->name(), QStringLiteral("Alpha"));
    QCOMPARE(palettes.at(1)->name(), QStringLiteral("Beta"));
    QCOMPARE(palettes.at(0)->getColor(0).color, QColor(255, 0, 0));
    QCOMPARE(server->resourceByName(QStringLiteral("Beta")), palettes.at(1));
    QCOMPARE(server->resourceByFilename(QStringLiteral("a.gpl")), palettes.at(0));
}

void KoResourceServerTest::testAddedResourcePersists()
{
    {
        auto server = createServer();
        QSignalSpy addedSpy(server.get(), &KoResourceServerBase::resourceAdded);

        auto palette = std::make_unique<KoColorSet>(server->saveLocation() + QStringLiteral("user.gpl"));
        palette->setName(QStringLiteral("User"));
        palette->add({QColor(0, 255, 0), QStringLiteral("Green")});
        palette->setValid(true);
        QVERIFY(server->addResource(palette.get()));
        palette.release();
        QCOMPARE(addedSpy.count(), 1);
        QCOMPARE(server->resourceCount(), 3);
    }

    // A new session finds the saved palette again
    auto server = createServer();
    QCOMPARE(server->resourceCount(), 3);
    KoColorSet *palette = server->resourceByName(QStringLiteral("User"));
    QVERIFY(palette);
    QCOMPARE(palette->getColor(0).color, QColor(0, 255, 0));
}

void KoResourceServerTest::testRemoveBlacklists()
{
    {
        auto server = createServer();
        QSignalSpy removingSpy(server.get(), &KoResourceServerBase::removingResource);
        QVERIFY(server->removeResourceAndBlacklist(server->resourceByName(QStringLiteral("Alpha"))));
        QCOMPARE(removingSpy.count(), 1);
        QCOMPARE(server->resourceCount(), 1);
        QVERIFY(!server->resourceByName(QStringLiteral("Alpha")));
    }

    // The system file stays, but is hidden in the next session
    QVERIFY(QFile::exists(m_systemDir.filePath(QStringLiteral("a.gpl"))));
    auto server = createServer();
    QCOMPARE(server->resourceCount(), 1);
    QCOMPARE(server->resources().at(0)->name(), QStringLiteral("Beta"));
}

void KoResourceServerTest::testImport()
{
    QTemporaryDir importDir;
    const QString path = importDir.filePath(QStringLiteral("imported.gpl"));
    writePalette(path, QStringLiteral("Imported"), QStringLiteral("1 2 3"));

    {
        auto server = createServer();
        QVERIFY(server->importResourceFile(path));
        QCOMPARE(server->resourceCount(), 3);
        KoColorSet *palette = server->resourceByName(QStringLiteral("Imported"));
        QVERIFY(palette);
        QVERIFY(palette->filename().startsWith(server->saveLocation()));
    }

    // The copy survives without the original
    QFile::remove(path);
    auto server = createServer();
    QVERIFY(server->resourceByName(QStringLiteral("Imported")));
}

static KoResource *resourceAt(const QModelIndex &index)
{
    return static_cast<KoResource *>(index.internalPointer());
}

void KoResourceServerTest::testModel()
{
    auto server = createServer();
    KoResourceModel model(server.get());
    model.setColumnCount(1);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(resourceAt(model.index(1, 0)), server->resourceByName(QStringLiteral("Beta")));
    QCOMPARE(model.indexFromResource(server->resourceByName(QStringLiteral("Alpha"))), model.index(0, 0));

    model.setColumnCount(4);
    QCOMPARE(model.rowCount(), 1);
    QVERIFY(!model.index(0, 2).isValid());

    server->removeResourceFromServer(server->resourceByName(QStringLiteral("Alpha")));
    QCOMPARE(resourceAt(model.index(0, 0)), server->resourceByName(QStringLiteral("Beta")));
}

QTEST_MAIN(KoResourceServerTest)

#include "KoResourceServerTest.moc"
