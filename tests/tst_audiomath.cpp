// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/Types.h"
#include "hardware/HardwareProfiler.h"
#include <QtTest>

using namespace vas;

class TstAudioMath : public QObject
{
    Q_OBJECT
private slots:
    void decibels()
    {
        QVERIFY(qAbs(dbToLin(0) - 1.0) < 1e-12);
        QVERIFY(qAbs(dbToLin(-6.0206) - 0.5) < 1e-4);
        QCOMPARE(dbToLin(-90), 0.0);
        QVERIFY(qAbs(linToDb(0.5) + 6.0206) < 1e-3);
        QCOMPARE(linToDb(0), -90.0);
    }
    void profiles()
    {
        QCOMPARE(profileById("basic").cameras, 2);
        QCOMPARE(profileById("standard").size, QSize(1920, 1080));
        QCOMPARE(profileById("anything").id, QString("pro"));
        QCOMPARE(profileById("pro").fps, 60);
    }
    void recommendationFollowsWhitePaper()
    {
        QCOMPARE(HardwareProfiler::recommend(8, 15.5), QString("basic"));
        QCOMPARE(HardwareProfiler::recommend(12, 31.2), QString("standard"));
        QCOMPARE(HardwareProfiler::recommend(16, 62.7), QString("pro"));
    }
    void storageMaths()
    {
        // White paper 8: 20 Mbps ≈ 9 GB per hour per stream; 7 streams ≈ 63 GB/h.
        const double gbPerHour = 20e6 / 8 * 3600 / 1e9;
        QVERIFY(qAbs(gbPerHour - 9.0) < 0.01);
        QVERIFY(qAbs(gbPerHour * 7 - 63.0) < 0.1);
    }
};

QTEST_GUILESS_MAIN(TstAudioMath)
#include "tst_audiomath.moc"
