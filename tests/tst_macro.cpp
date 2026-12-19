// SPDX-License-Identifier: GPL-3.0-or-later
#include "macro/MacroEngine.h"
#include "switcher/SwitcherEngine.h"
#include <QSignalSpy>
#include <QtTest>

using namespace vas;

class TstMacro : public QObject
{
    Q_OBJECT
private slots:
    void builtInsLoad()
    {
        SwitcherEngine sw;
        MacroEngine m(&sw, nullptr);
        m.loadDefaults(QStringLiteral("/nonexistent/macros.json"));
        QCOMPARE(m.macros().size(), 8);
    }
    void runsStepsWithWaits()
    {
        SwitcherEngine sw;
        MacroEngine m(&sw, nullptr);
        QVERIFY(m.load(R"([{"id":"t","steps":[{"op":"program","src":3},{"op":"wait","ms":30},{"op":"usk","on":true},{"op":"uskFill","src":4}]}])"));
        QSignalSpy done(&m, &MacroEngine::finished);
        QVERIFY(m.run("t"));
        QCOMPARE(sw.program(), 3);
        QVERIFY(!sw.uskOnAir()); // still waiting
        QVERIFY(done.wait(1000));
        QVERIFY(sw.uskOnAir());
        QCOMPARE(sw.uskFill(), 4);
        QCOMPARE(done.first().at(1).toBool(), true);
    }
    void stopAborts()
    {
        SwitcherEngine sw;
        MacroEngine m(&sw, nullptr);
        QVERIFY(m.load(R"([{"id":"t","steps":[{"op":"wait","ms":500},{"op":"dsk1","on":true}]}])"));
        m.run("t");
        m.stop();
        QTest::qWait(600);
        QVERIFY(!sw.dsk1OnAir());
    }
    void rejectsUnknownOps()
    {
        SwitcherEngine sw;
        MacroEngine m(&sw, nullptr);
        QString err;
        m.load(R"([{"id":"bad","steps":[{"op":"formatDisk"}]}])", &err);
        QCOMPARE(m.macros().size(), 0);
        QVERIFY(!err.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstMacro)
#include "tst_macro.moc"
