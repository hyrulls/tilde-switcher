// SPDX-License-Identifier: GPL-3.0-or-later
#include "Compositor.h"
#include "capture/SourceManager.h"
#include "core/Types.h"
#include "video/FrameHub.h"

#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <algorithm>
#include <cmath>

namespace vas {

namespace {
constexpr double kDesignW = 960.0; // graphics are laid out on a 960×540 grid
constexpr double kDesignH = 540.0;
const QColor kRed(0xff, 0x3b, 0x30), kYellow(0xff, 0xc2, 0x1a);

double ease(double t) { return t < 0.5 ? 2 * t * t : 1 - std::pow(-2 * t + 2, 2) / 2; }

void drawFull(QPainter &p, const QImage &img, QSize size, double opacity = 1.0)
{
    if (img.isNull() || opacity <= 0)
        return;
    p.setOpacity(opacity);
    if (img.size() == size)
        p.drawImage(0, 0, img);
    else
        p.drawImage(QRect(QPoint(0, 0), size), img);
    p.setOpacity(1.0);
}

QFont boldFont(double px)
{
    QFont f(QStringLiteral("Sans"));
    f.setBold(true);
    f.setPixelSize(std::max(1, int(px)));
    return f;
}

void drawStinger(QPainter &p, double pos, QSize size, const QString &label)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size.width() / kDesignW, size.height() / kDesignH);
    const double W = kDesignW, H = kDesignH;
    const double o = (pos - 0.5) * 2.8 * W, sl = 0.2 * W;
    auto band = [&](double x0, double x1, const QColor &c) {
        QPainterPath path;
        path.moveTo(o + x0 + sl, 0);
        path.lineTo(o + x1 + sl, 0);
        path.lineTo(o + x1, H);
        path.lineTo(o + x0, H);
        path.closeSubpath();
        p.fillPath(path, c);
    };
    band(1.2 * W, 1.32 * W, kYellow);
    band(1.36 * W, 1.4 * W, Qt::white);
    band(-0.2 * W, 1.2 * W, QColor(0xd8, 0x23, 0x1a));
    band(-0.2 * W, 0.05 * W, QColor(0xa3, 0x15, 0x0e));
    p.setFont(boldFont(60));
    p.setPen(Qt::white);
    p.drawText(QRectF(o + 0.05 * W, 0, W, H), Qt::AlignCenter, label);
    p.restore();
}
} // namespace

Compositor::Compositor(SwitcherEngine *switcher, SourceManager *sources, FrameHub *hub)
    : m_switcher(switcher), m_sources(sources), m_hub(hub)
{
}

Compositor::~Compositor() = default;

CompositorStats Compositor::stats() const { return {m_statFps.load(), m_statRender.load(), m_statDropped.load()}; }

void Compositor::start(QSize size, int fps)
{
    m_size = size;
    m_previewSize = QSize(960, 540).boundedTo(size);
    m_fps = std::clamp(fps, 1, 120);
    if (!m_timer) {
        m_timer = new QTimer(this);
        m_timer->setTimerType(Qt::PreciseTimer);
        connect(m_timer, &QTimer::timeout, this, &Compositor::renderFrame);
    }
    m_clock.restart();
    m_lastFrame = -1;
    m_lastMv = -1;
    m_statDropped = 0;
    m_timer->start(1000 / m_fps);
}

void Compositor::stop()
{
    if (m_timer)
        m_timer->stop();
}

QRectF Compositor::pipRect(const SwitcherSnapshot &s, QSize size)
{
    const double k = size.height() / kDesignH;
    const double w = size.width() * s.pipSize / 100.0, h = w * 9.0 / 16.0, m = 28 * k;
    const double x = s.pipCorner.endsWith('l') ? m : size.width() - w - m;
    const double y = s.pipCorner.startsWith('t') ? m : size.height() - h - m;
    return {x, y, w, h};
}

void Compositor::drawTransition(QPainter &p, const QImage &a, const QImage &b, const SwitcherSnapshot &s, QSize size)
{
    const double pos = s.position;
    const QString &t = s.type;
    if (b.isNull() || pos <= 0 || t == QLatin1String("cut")) {
        drawFull(p, a, size);
        return;
    }
    if (t == QLatin1String("mix")) {
        drawFull(p, a, size);
        drawFull(p, b, size, pos);
    } else if (t == QLatin1String("dip") || t == QLatin1String("fade")) {
        const QColor c = t == QLatin1String("fade") ? QColor(Qt::black) : s.dipColor;
        drawFull(p, pos < 0.5 ? a : b, size);
        p.setOpacity(pos < 0.5 ? pos * 2 : (1 - pos) * 2);
        p.fillRect(QRect(QPoint(0, 0), size), c);
        p.setOpacity(1);
    } else if (t == QLatin1String("wipe")) {
        const double W = size.width(), H = size.height();
        drawFull(p, a, size);
        QPainterPath clip;
        QLineF edge;
        if (s.wipe == QLatin1String("h")) {
            clip.addRect(0, 0, W * pos, H);
            edge = {W * pos, 0, W * pos, H};
        } else if (s.wipe == QLatin1String("v")) {
            clip.addRect(0, 0, W, H * pos);
            edge = {0, H * pos, W, H * pos};
        } else if (s.wipe == QLatin1String("iris")) {
            const double r = pos * std::hypot(W, H) / 2;
            clip.addEllipse(QPointF(W / 2, H / 2), r, r);
        } else {
            const double x = pos * (W + H);
            clip.moveTo(0, 0);
            clip.lineTo(x, 0);
            clip.lineTo(x - H, H);
            clip.lineTo(0, H);
            clip.closeSubpath();
            edge = {x, 0, x - H, H};
        }
        p.save();
        p.setClipPath(clip);
        drawFull(p, b, size);
        p.restore();
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(kYellow, std::max(2.0, H / 135.0)));
        p.setBrush(Qt::NoBrush);
        if (s.wipe == QLatin1String("iris"))
            p.drawPath(clip);
        else
            p.drawLine(edge);
        p.restore();
    } else if (t == QLatin1String("stinger")) {
        drawFull(p, pos < 0.5 ? a : b, size);
        drawStinger(p, pos, size, s.stingerLabel);
    } else {
        drawFull(p, a, size);
    }
}

QImage Compositor::buildKeyMatte(const QImage &fillIn, const SwitcherSnapshot &s, QSize matteSize)
{
    if (fillIn.isNull())
        return {};
    QImage fill = fillIn.scaled(matteSize, Qt::IgnoreAspectRatio, Qt::FastTransformation).convertToFormat(QImage::Format_RGB32);
    QImage out(matteSize, QImage::Format_ARGB32_Premultiplied);
    const double thr = s.uskThreshold, soft = std::max(1, s.uskSoftness);
    const bool luma = s.uskMode == QLatin1String("luma");
    const bool green = s.uskKeyColor == QLatin1String("green");
    for (int y = 0; y < matteSize.height(); ++y) {
        const QRgb *in = reinterpret_cast<const QRgb *>(fill.constScanLine(y));
        QRgb *o = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < matteSize.width(); ++x) {
            int r = qRed(in[x]), g = qGreen(in[x]), b = qBlue(in[x]);
            double a;
            if (luma) {
                const double yv = 0.2126 * r + 0.7152 * g + 0.0722 * b;
                a = std::clamp((yv - thr) / soft, 0.0, 1.0);
            } else {
                const int k = green ? g - std::max(r, b) : b - std::max(r, g);
                a = 1.0 - std::clamp((k - thr * 0.5) / soft * 2.0, 0.0, 1.0);
                if (s.uskSpill && a > 0) { // spill suppression
                    if (green) {
                        const int m = std::max(r, b);
                        if (g > m)
                            g = m + (g - m) / 4;
                    } else {
                        const int m = std::max(r, g);
                        if (b > m)
                            b = m + (b - m) / 4;
                    }
                }
            }
            const int ai = int(a * 255.0 + 0.5);
            o[x] = qRgba(r * ai / 255, g * ai / 255, b * ai / 255, ai);
        }
    }
    return out;
}

void Compositor::drawKeyers(QPainter &p, const SwitcherSnapshot &s, const QImage &matte, const QImage &pipFrame, QSize size)
{
    if (s.uskAlpha > 0 && !matte.isNull()) {
        p.save();
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.setOpacity(s.uskAlpha);
        p.drawImage(QRect(QPoint(0, 0), size), matte);
        p.restore();
    }
    if (s.pipAlpha > 0 && !pipFrame.isNull()) {
        const QRectF r = pipRect(s, size);
        const double k = size.height() / kDesignH;
        p.save();
        p.setOpacity(s.pipAlpha);
        p.fillRect(r.translated(6 * k, 8 * k), QColor(0, 0, 0, 130));
        p.drawImage(r, pipFrame);
        p.setPen(QPen(Qt::white, std::max(2.0, 3 * k)));
        p.drawRect(r);
        p.restore();
    }
}

void Compositor::drawDownstream(QPainter &p, const SwitcherSnapshot &s, QSize size, double t)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.scale(size.width() / kDesignW, size.height() / kDesignH);
    const double W = kDesignW, H = kDesignH;

    // DSK 1 — logo bug
    if (s.dsk1Alpha > 0) {
        p.setOpacity(s.dsk1Alpha);
        if (!s.logo.isNull()) {
            const double w = 150, h = w * s.logo.height() / std::max(1, s.logo.width());
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.drawImage(QRectF(W - w - 28, 26, w, h), s.logo);
        } else {
            const QFont f = boldFont(22);
            const QFontMetricsF fm(f);
            const double w1 = fm.horizontalAdvance(s.liveLabel), w2 = fm.horizontalAdvance(QStringLiteral("VAS"));
            const double bw = w1 + w2 + 58, bx = W - 26 - bw;
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 0, 0, 160));
            p.drawRoundedRect(QRectF(bx, 24, bw, 46), 8, 8);
            p.setOpacity(s.dsk1Alpha * (0.55 + 0.45 * std::sin(t * 4)));
            p.setBrush(kRed);
            p.drawEllipse(QPointF(bx + 20, 47), 7, 7);
            p.setOpacity(s.dsk1Alpha);
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(QPointF(bx + 34, 55), s.liveLabel);
            p.setPen(kYellow);
            p.drawText(QPointF(bx + 44 + w1, 55), QStringLiteral("VAS"));
        }
        p.setOpacity(1);
    }

    // DSK 2 — lower third with slide-in reveal
    if (s.dsk2Alpha > 0 || s.dsk2Progress > 0) {
        const double e = ease(s.dsk2Progress), x = 56, y = H - 138, w = 560 * e;
        p.setOpacity(std::min(1.0, s.dsk2Alpha * 1.5));
        p.fillRect(QRectF(x, y, 10, 84), kRed);
        p.save();
        p.setClipRect(QRectF(x + 10, y, w, 84));
        p.fillRect(QRectF(x + 10, y, 560, 52), QColor(14, 17, 23, 232));
        p.fillRect(QRectF(x + 10, y + 52, 560, 32), kYellow);
        p.setFont(boldFont(30));
        p.setPen(Qt::white);
        p.drawText(QPointF(x + 28, y + 38), s.ltName);
        QFont f2 = boldFont(19);
        f2.setBold(false);
        f2.setWeight(QFont::DemiBold);
        p.setFont(f2);
        p.setPen(QColor(0x1d, 0x14, 0x00));
        p.drawText(QPointF(x + 28, y + 74), s.ltTitle);
        p.restore();
        p.setOpacity(1);
    }
    p.restore();
}

void Compositor::renderFrame()
{
    const qint64 now = m_clock.elapsed();
    const double interval = 1000.0 / m_fps;
    if (m_lastFrame >= 0 && now - m_lastFrame > interval * 1.8)
        m_statDropped += quint64((now - m_lastFrame) / interval) - 1;
    m_lastFrame = now;
    QElapsedTimer work;
    work.start();

    const SwitcherSnapshot s = m_switcher->snapshot();
    const QImage a = m_sources->frame(s.program).image;
    const QImage b = s.position > 0 ? m_sources->frame(s.preview).image : QImage();
    const QImage pvSrc = m_sources->frame(s.preview).image;
    QImage matte, pipFrame;
    if (s.uskAlpha > 0)
        matte = buildKeyMatte(m_sources->frame(s.uskFill).image, s, QSize(480, 270));
    if (s.pipAlpha > 0)
        pipFrame = m_sources->frame(s.pipSource).image;

    // Mix/effects bus -> Clean Feed
    QImage me(m_size, QImage::Format_RGB32);
    {
        QPainter p(&me);
        drawTransition(p, a, b, s, m_size);
        drawKeyers(p, s, matte, pipFrame, m_size);
    }
    // Program = Clean Feed + downstream keyers + fade to black
    QImage program = me.copy();
    {
        QPainter p(&program);
        drawDownstream(p, s, m_size, now / 1000.0);
        if (s.ftb > 0) {
            p.setOpacity(s.ftb);
            p.fillRect(program.rect(), Qt::black);
        }
    }
    // Preview (half resolution is plenty for a monitor)
    QImage preview(m_previewSize, QImage::Format_RGB32);
    {
        QPainter p(&preview);
        drawFull(p, pvSrc, m_previewSize);
        drawKeyers(p, s, matte, pipFrame, m_previewSize);
        drawDownstream(p, s, m_previewSize, now / 1000.0);
    }

    m_hub->publish(QStringLiteral("clean"), me);
    m_hub->publish(QStringLiteral("program"), program);
    m_hub->publish(QStringLiteral("preview"), preview);

    // Multiview refreshes at its own (adaptive) rate.
    const int mvRate = std::max(1, m_mvRate.load());
    if (m_lastMv < 0 || now - m_lastMv >= 1000 / mvRate - 2) {
        m_lastMv = now;
        const QSize tile(384, 216);
        for (int i = 0; i <= kSourceMP1; ++i) {
            const auto f = m_sources->frame(i);
            m_hub->publish(QStringLiteral("mv%1").arg(i), f.image.scaled(tile, Qt::IgnoreAspectRatio, Qt::FastTransformation));
        }
        m_hub->publish(QStringLiteral("mvclean"), me.scaled(tile, Qt::IgnoreAspectRatio, Qt::FastTransformation));
    }
    // ISO feeds (optional per-input recording) at full rate, only when used.
    for (int i = 0; i < kCameraSlots; ++i) {
        const QString ch = QStringLiteral("iso%1").arg(i);
        if (m_hub->hasSinks(ch))
            m_hub->publish(ch, m_sources->frame(i).image);
    }

    ++m_frames;
    if (now - m_fpsWindow >= 1000) {
        m_statFps = m_frames * 1000.0 / std::max<qint64>(1, now - m_fpsWindow);
        m_frames = 0;
        m_fpsWindow = now;
    }
    const double ms = work.nsecsElapsed() / 1e6;
    m_statRender = m_statRender.load() * 0.9 + ms * 0.1;
}

} // namespace vas
