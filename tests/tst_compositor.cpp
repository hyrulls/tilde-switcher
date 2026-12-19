// SPDX-License-Identifier: GPL-3.0-or-later
#include "compositor/Compositor.h"
#include <QPainter>
#include <QtTest>

using namespace vas;

static QImage solid(QColor c, QSize s = {64, 36})
{
    QImage i(s, QImage::Format_RGB32);
    i.fill(c);
    return i;
}

class TstCompositor : public QObject
{
    Q_OBJECT
private slots:
    void mixAtHalfBlends()
    {
        SwitcherSnapshot s;
        s.type = "mix";
        s.position = 0.5;
        QImage out(64, 36, QImage::Format_RGB32);
        QPainter p(&out);
        Compositor::drawTransition(p, solid(Qt::black), solid(Qt::white), s, out.size());
        p.end();
        const int v = qRed(out.pixel(32, 18));
        QVERIFY2(v > 115 && v < 140, qPrintable(QString::number(v)));
    }
    void horizontalWipeSplitsFrame()
    {
        SwitcherSnapshot s;
        s.type = "wipe";
        s.wipe = "h";
        s.position = 0.5;
        QImage out(64, 36, QImage::Format_RGB32);
        QPainter p(&out);
        Compositor::drawTransition(p, solid(Qt::red), solid(Qt::blue), s, out.size());
        p.end();
        QCOMPARE(QColor(out.pixel(5, 18)), QColor(Qt::blue)); // left: incoming
        QCOMPARE(QColor(out.pixel(60, 18)), QColor(Qt::red)); // right: outgoing
    }
    void cutShowsProgramOnly()
    {
        SwitcherSnapshot s;
        s.type = "cut";
        s.position = 0.7;
        QImage out(64, 36, QImage::Format_RGB32);
        QPainter p(&out);
        Compositor::drawTransition(p, solid(Qt::green), solid(Qt::blue), s, out.size());
        p.end();
        QCOMPARE(QColor(out.pixel(10, 10)), QColor(Qt::green));
    }
    void chromaMatteRemovesGreenKeepsSubject()
    {
        QImage fill = solid(QColor(30, 200, 60), {40, 20});
        for (int y = 0; y < 20; ++y)
            for (int x = 0; x < 10; ++x)
                fill.setPixel(x, y, qRgb(200, 60, 50)); // red "presenter"
        SwitcherSnapshot s;
        s.uskMode = "chroma";
        s.uskKeyColor = "green";
        const QImage m = Compositor::buildKeyMatte(fill, s, {40, 20});
        QCOMPARE(qAlpha(m.pixel(30, 10)), 0);
        QCOMPARE(qAlpha(m.pixel(5, 10)), 255);
    }
    void pipCorners()
    {
        SwitcherSnapshot s;
        s.pipSize = 25;
        s.pipCorner = "tl";
        const QRectF r = Compositor::pipRect(s, {1920, 1080});
        QVERIFY(r.left() < 100 && r.top() < 100);
        QCOMPARE(r.width(), 480.0);
        s.pipCorner = "br";
        const QRectF r2 = Compositor::pipRect(s, {1920, 1080});
        QVERIFY(r2.right() > 1800 && r2.bottom() > 1000);
    }
};

QTEST_MAIN(TstCompositor)
#include "tst_compositor.moc"
