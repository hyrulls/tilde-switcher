// SPDX-License-Identifier: GPL-3.0-or-later
#include "switcher/SwitcherEngine.h"
#include <QSignalSpy>
#include <QtTest>

using namespace vas;

class TstSwitcher : public QObject
{
    Q_OBJECT
private slots:
    void cutSwapsPreviewAndProgram()
    {
        SwitcherEngine s;
        s.hotCut(0);
        s.setPreview(1);
        s.cut();
        QCOMPARE(s.program(), 1);
        QCOMPARE(s.preview(), 0);
    }
    void cutAndAutoAreDifferent()
    {
        SwitcherEngine s;
        s.hotCut(0);
        s.setPreview(2);
        s.setTransitionType("mix");
        s.setDurationMs(1000);
        s.tick(0);
        s.autoTransition();
        s.tick(500);
        QCOMPARE(s.program(), 0); // AUTO is gradual, not instant
        QVERIFY(qAbs(s.position() - 0.5) < 0.01);
        QVERIFY(s.inTransition());
        s.tick(1000);
        QCOMPARE(s.program(), 2);
        QVERIFY(!s.inTransition());
    }
    void tbarManualTransitionAndDirection()
    {
        SwitcherEngine s;
        s.hotCut(0);
        s.setPreview(1);
        s.setTbar(0.4);
        QVERIFY(qAbs(s.position() - 0.4) < 1e-9);
        s.setTbar(1.0);
        QCOMPARE(s.program(), 1);
        QCOMPARE(s.tbarValue(), 1.0); // bar rests at the far end, next move goes back down
        s.setTbar(0.75);
        QVERIFY(qAbs(s.position() - 0.25) < 1e-9);
    }
    void profileLimitsInputs()
    {
        SwitcherEngine s;
        s.setCameraCount(2);
        QSignalSpy spy(&s, &SwitcherEngine::rejected);
        QVERIFY(!s.hotCut(4));
        QCOMPARE(spy.count(), 1);
        QVERIFY(s.isAvailable(1));
        QVERIFY(s.isAvailable(6)); // MP1/BARS/BLK always available
    }
    void ftbAndKeyerFades()
    {
        SwitcherEngine s;
        s.setFtbRateMs(1000);
        s.tick(0);
        s.toggleFtb();
        s.setDsk2OnAir(true);
        for (int t = 16; t <= 1200; t += 16)
            s.tick(t);
        const auto snap = s.snapshot();
        QCOMPARE(snap.ftb, 1.0);
        QCOMPARE(snap.dsk2Alpha, 1.0);
        QCOMPARE(snap.dsk2Progress, 1.0);
    }
    void rejectsInvalidSettings()
    {
        SwitcherEngine s;
        s.setTransitionType("explode");
        QCOMPARE(s.transitionType(), QString("mix"));
        s.setDurationMs(1);
        QCOMPARE(s.durationMs(), 40);
        s.setUskFill(8); // BLK cannot be a key fill
        QCOMPARE(s.uskFill(), 4);
    }
};

QTEST_GUILESS_MAIN(TstSwitcher)
#include "tst_switcher.moc"
