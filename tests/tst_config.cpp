// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/ConfigManager.h"
#include <QTemporaryDir>
#include <QtTest>

using namespace vas;

class TstConfig : public QObject
{
    Q_OBJECT
private slots:
    void roundTripAndPersistence()
    {
        QTemporaryDir dir;
        const QString db = dir.filePath("config.sqlite");
        {
            ConfigManager c(db);
            QVERIFY(c.isOpen());
            c.setValue("app/profile", "standard");
            c.setValue("audio/channels", QVariantList{QVariantMap{{"faderDb", -6.5}}});
            c.setValue("app/firstRun", false);
        }
        ConfigManager c2(db); // survives a restart / upgrade
        QCOMPARE(c2.value("app/profile").toString(), QString("standard"));
        QCOMPARE(c2.value("audio/channels").toList().first().toMap().value("faderDb").toDouble(), -6.5);
        QCOMPARE(c2.value("app/firstRun", true).toBool(), false);
        QCOMPARE(c2.value("missing", 42).toInt(), 42);
        c2.remove("app/profile");
        QVERIFY(!c2.value("app/profile").isValid());
    }
};

QTEST_GUILESS_MAIN(TstConfig)
#include "tst_config.moc"
