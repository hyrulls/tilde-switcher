// SPDX-License-Identifier: GPL-3.0-or-later
#include "compositor/Compositor.h"
#include "core/Types.h"
#include "switcher/SwitcherEngine.h"
#include <QPainter>
#include <QtTest>

using namespace vas;

class TstSuperSource : public QObject
{
    Q_OBJECT
private slots:
    void layoutsFitAndDoNotOverlap_data()
    {
        QTest::addColumn<QString>("layout");
        QTest::addColumn<int>("boxes");
        QTest::newRow("2up") << "2up" << 2;
        QTest::newRow("2x2") << "2x2" << 4;
        QTest::newRow("3x2") << "3x2" << 6;
        QTest::newRow("1+5") << "1+5" << 6;
    }
    void layoutsFitAndDoNotOverlap()
    {
        QFETCH(QString, layout);
        QFETCH(int, boxes);
        for (QSize size : {QSize(1920, 1080), QSize(1280, 720)}) {
            const auto r = Compositor::superSourceLayout(layout, size);
            QCOMPARE(r.size(), boxes);
            QCOMPARE(SwitcherEngine::boxCountForLayout(layout), boxes);
            const QRectF frame(0, 0, size.width(), size.height());
            for (int i = 0; i < r.size(); ++i) {
                QVERIFY2(frame.contains(r[i]), qPrintable(layout));
                QVERIFY(qAbs(r[i].width() / r[i].height() - 16.0 / 9.0) < 0.01); // every box is 16:9
                for (int j = i + 1; j < r.size(); ++j)
                    QVERIFY2(!r[i].intersects(r[j]), qPrintable(layout));
            }
        }
        // 1+5: the first box is the large one
        const auto r = Compositor::superSourceLayout("1+5", {1920, 1080});
        QVERIFY(r[0].width() > 3 * r[1].width());
    }
    void rendersEachSourceInItsBox()
    {
        SwitcherSnapshot s;
        s.ssrcLayout = "2x2";
        s.ssrcBoxes = {0, 1, 2, -1, -1, -1};
        s.ssrcLabels = false;
        const QColor cols[] = {Qt::red, Qt::green, Qt::blue};
        QImage out(1280, 720, QImage::Format_RGB32);
        QPainter p(&out);
        Compositor::drawSuperSource(p, s, out.size(), [&](int i) {
            QImage f(64, 36, QImage::Format_RGB32);
            f.fill(cols[i]);
            return f;
        }, [](int) { return QString(); });
        p.end();
        const auto r = Compositor::superSourceLayout("2x2", out.size());
        for (int b = 0; b < 3; ++b)
            QCOMPARE(QColor(out.pixel(r[b].center().toPoint())), cols[b]);
        QVERIFY(QColor(out.pixel(r[3].center().toPoint())).value() < 80); // empty box stays dark
    }
    void talkingHighlightDrawsYellowBorder()
    {
        SwitcherSnapshot s;
        s.ssrcLayout = "2up";
        s.ssrcBoxes = {0, 1, -1, -1, -1, -1};
        s.ssrcLabels = false;
        s.talkingMask = 1 << 1;
        QImage out(1280, 720, QImage::Format_RGB32);
        QPainter p(&out);
        Compositor::drawSuperSource(p, s, out.size(), [](int) {
            QImage f(64, 36, QImage::Format_RGB32);
            f.fill(Qt::black);
            return f;
        }, [](int) { return QString(); });
        p.end();
        const auto r = Compositor::superSourceLayout("2up", out.size());
        const QColor speaking(out.pixel(QPointF(r[1].center().x(), r[1].top()).toPoint()));
        const QColor quiet(out.pixel(QPointF(r[0].center().x(), r[0].top()).toPoint()));
        QVERIFY(speaking.red() > 200 && speaking.green() > 150 && speaking.blue() < 80);
        QVERIFY(qAbs(quiet.red() - quiet.blue()) < 40); // neutral white/grey border
    }
    void switcherValidatesBoxes()
    {
        SwitcherEngine sw;
        sw.setSsrcBox(0, kSourceSuperSource); // no recursion
        QCOMPARE(sw.ssrcBoxes().at(0).toInt(), 0);
        sw.setSsrcBox(0, kSourceBlack);
        QCOMPARE(sw.ssrcBoxes().at(0).toInt(), 0);
        sw.setSsrcBox(2, -1);
        QCOMPARE(sw.ssrcBoxes().at(2).toInt(), -1);
        sw.setSsrcLayout("nonsense");
        QCOMPARE(sw.ssrcLayout(), QString("2x2"));
        QVERIFY(sw.isAvailable(kSourceSuperSource));
        QVERIFY(sw.hotCut(kSourceSuperSource));
        QCOMPARE(sw.program(), kSourceSuperSource);
    }
};

QTEST_MAIN(TstSuperSource)
#include "tst_supersource.moc"
