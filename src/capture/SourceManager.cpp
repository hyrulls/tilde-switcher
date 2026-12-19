// SPDX-License-Identifier: GPL-3.0-or-later
#include "SourceManager.h"
#include "DeviceDiscovery.h"

#include <QDebug>
#include <QFileInfo>
#include <QPainter>
#include <QPainterPath>
#include <QUrl>
#include <cmath>
#include <numbers>

#include <gst/app/gstappsink.h>
#include <gst/gst.h>
#include <gst/video/video.h>

namespace vas {

struct SourceManager::Slot {
    int index = 0;
    QString name;
    QString kind = QStringLiteral("test");
    QString param;
    QString detail;
    QString format;
    GstElement *pipe = nullptr;
    quint64 generation = 0;
    QImage frame;
    qint64 lastFrameMs = -1;
    qint64 startedMs = 0;
    qint64 restartAtMs = -1;
    bool simulatedLoss = false;
    bool error = false;
    bool lastSignal = false;
    int framesThisSecond = 0;
    qint64 fpsWindowStart = 0;
    int measuredFps = 0;
};

namespace {
const char *kPatterns[] = {"ball", "spokes", "pinwheel", "circular", "gradient", "colors"};

struct CallbackCtx {
    SourceManager *mgr;
    int slot;
    quint64 generation;
};
} // namespace

struct SinkCallbacks {
    static GstFlowReturn newSample(GstAppSink *sink, gpointer user)
    {
        auto *ctx = static_cast<CallbackCtx *>(user);
        GstSample *sample = gst_app_sink_pull_sample(sink);
        if (!sample)
            return GST_FLOW_OK;
        GstVideoInfo info;
        GstBuffer *buf = gst_sample_get_buffer(sample);
        GstCaps *caps = gst_sample_get_caps(sample);
        GstMapInfo map;
        if (caps && gst_video_info_from_caps(&info, caps) && gst_buffer_map(buf, &map, GST_MAP_READ)) {
            QImage img(map.data, GST_VIDEO_INFO_WIDTH(&info), GST_VIDEO_INFO_HEIGHT(&info),
                       GST_VIDEO_INFO_PLANE_STRIDE(&info, 0), QImage::Format_RGB32);
            const QString fmt = QStringLiteral("%1×%2").arg(info.width).arg(info.height);
            ctx->mgr->onFrame(ctx->slot, ctx->generation, img.copy(), fmt);
            gst_buffer_unmap(buf, &map);
        }
        gst_sample_unref(sample);
        return GST_FLOW_OK;
    }
};

SourceManager::SourceManager(DeviceDiscovery *devices, QObject *parent)
    : QAbstractListModel(parent), m_devices(devices)
{
    m_clock.start();
    const QStringList defaults = {QStringLiteral("Podium"),       QStringLiteral("Dewan Luas"),
                                  QStringLiteral("Panel"),        QStringLiteral("Slaid PC"),
                                  QStringLiteral("Skrin Hijau"),  QStringLiteral("Audiens"),
                                  QStringLiteral("Media Player"), QStringLiteral("Color Bars"),
                                  QStringLiteral("Black"),        QStringLiteral("SuperSource")};
    for (int i = 0; i < kSourceCount; ++i) {
        m_slots[i] = std::make_unique<Slot>();
        m_slots[i]->index = i;
        m_slots[i]->name = defaults[i];
        m_slots[i]->kind = i < kCameraSlots ? QStringLiteral("test") : QStringLiteral("generator");
    }
    connect(&m_busTimer, &QTimer::timeout, this, &SourceManager::pollBuses);
    m_busTimer.start(200);
}

SourceManager::~SourceManager()
{
    for (int i = 0; i < kSourceCount; ++i)
        teardownSlot(i);
}

int SourceManager::rowCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : kSourceCount; }

QHash<int, QByteArray> SourceManager::roleNames() const
{
    return {{IndexRole, "index"},   {BusRole, "bus"},       {NameRole, "name"},
            {KindRole, "kind"},     {DetailRole, "detail"}, {FormatRole, "format"},
            {SignalRole, "signal"}, {AvailableRole, "available"}, {SimulatedLossRole, "simulatedLoss"}};
}

QVariant SourceManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= kSourceCount)
        return {};
    const int i = index.row();
    QMutexLocker l(&m_mx);
    const Slot &s = *m_slots[i];
    switch (role) {
    case IndexRole: return i;
    case BusRole: return busName(i);
    case NameRole: return s.name;
    case KindRole: return s.kind;
    case DetailRole: return s.detail;
    case FormatRole: return s.format;
    case SignalRole: return s.lastSignal;
    case AvailableRole: return i >= kCameraSlots || i < m_cameras;
    case SimulatedLossRole: return s.simulatedLoss;
    }
    return {};
}

void SourceManager::emitRow(int i)
{
    const QModelIndex idx = index(i);
    emit dataChanged(idx, idx);
    emit slotsChanged();
}

QStringList SourceManager::names() const
{
    QMutexLocker l(&m_mx);
    QStringList n;
    for (const auto &s : m_slots)
        n << s->name;
    return n;
}

int SourceManager::signalMask() const
{
    QMutexLocker l(&m_mx);
    int m = 0;
    for (int i = 0; i < kSourceCount; ++i)
        if (i >= kCameraSlots || m_slots[i]->lastSignal)
            m |= 1 << i;
    return m;
}

void SourceManager::configure(QSize size, int fps, int cameras)
{
    for (int i = 0; i < kSourceCount; ++i)
        teardownSlot(i);
    {
        QMutexLocker l(&m_mx);
        m_size = size;
        m_fps = fps;
        m_cameras = cameras;
        m_bars = QImage();
    }
    for (int i = 0; i < kCameraSlots; ++i)
        if (i < cameras)
            buildSlot(i);
    beginResetModel();
    endResetModel();
    emit slotsChanged();
}

void SourceManager::setGeneratorLabels(const QString &t, const QString &s, const QString &n)
{
    QMutexLocker l(&m_mx);
    m_mp1Title = t;
    m_mp1Subtitle = s;
    m_noSignal = n;
}

QString SourceManager::name(int i) const
{
    QMutexLocker l(&m_mx);
    return (i >= 0 && i < kSourceCount) ? m_slots[i]->name : QString();
}
QString SourceManager::kind(int i) const
{
    QMutexLocker l(&m_mx);
    return (i >= 0 && i < kSourceCount) ? m_slots[i]->kind : QString();
}
QString SourceManager::param(int i) const
{
    QMutexLocker l(&m_mx);
    return (i >= 0 && i < kSourceCount) ? m_slots[i]->param : QString();
}

bool SourceManager::hasSignal(int i) const
{
    QMutexLocker l(&m_mx);
    return (i >= 0 && i < kSourceCount) ? m_slots[i]->lastSignal : false;
}

void SourceManager::setName(int i, const QString &n)
{
    if (i < 0 || i >= kSourceCount || n.trimmed().isEmpty())
        return;
    {
        QMutexLocker l(&m_mx);
        m_slots[i]->name = n.trimmed().left(32);
    }
    emitRow(i);
}

void SourceManager::setSimulatedLoss(int i, bool lost)
{
    if (i < 0 || i >= kCameraSlots)
        return;
    {
        QMutexLocker l(&m_mx);
        m_slots[i]->simulatedLoss = lost;
    }
    emitRow(i);
}

bool SourceManager::setSource(int i, const QString &kind, const QString &param)
{
    if (i < 0 || i >= kCameraSlots)
        return false;
    if ((kind == QLatin1String("file") || kind == QLatin1String("image")) && !QFileInfo::exists(param))
        return false;
    teardownSlot(i);
    {
        QMutexLocker l(&m_mx);
        m_slots[i]->kind = kind;
        m_slots[i]->param = param;
    }
    if (i < m_cameras)
        buildSlot(i);
    emitRow(i);
    return true;
}

void SourceManager::teardownSlot(int i)
{
    GstElement *pipe = nullptr;
    {
        QMutexLocker l(&m_mx);
        Slot &s = *m_slots[i];
        pipe = s.pipe;
        s.pipe = nullptr;
        ++s.generation; // late callbacks from the old pipeline are ignored
        s.frame = QImage();
        s.lastFrameMs = -1;
        s.format.clear();
    }
    if (pipe) {
        gst_element_set_state(pipe, GST_STATE_NULL);
        gst_object_unref(pipe);
    }
}

void SourceManager::buildSlot(int i)
{
    Slot &s = *m_slots[i];
    const QString caps = QStringLiteral("video/x-raw,format=BGRx,width=%1,height=%2,framerate=%3/1")
                             .arg(m_size.width())
                             .arg(m_size.height())
                             .arg(m_fps);
    const QString sinkDesc = QStringLiteral("appsink name=sink max-buffers=1 drop=true sync=false");
    GError *err = nullptr;
    GstElement *pipe = nullptr;
    GstElement *sinkHolder = nullptr; // element that contains the appsink

    s.error = false;
    s.restartAtMs = -1;
    s.startedMs = m_clock.elapsed();

    if (s.kind == QLatin1String("image")) {
        QImage img(s.param);
        if (!img.isNull()) {
            img = img.scaled(m_size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)
                      .convertToFormat(QImage::Format_RGB32);
            img = img.copy((img.width() - m_size.width()) / 2, (img.height() - m_size.height()) / 2,
                           m_size.width(), m_size.height());
        }
        QMutexLocker l(&m_mx);
        s.frame = img;
        s.detail = QFileInfo(s.param).fileName();
        s.format = img.isNull() ? QString() : QStringLiteral("%1×%2 · still").arg(img.width()).arg(img.height());
        s.error = img.isNull();
        return;
    }

    if (s.kind == QLatin1String("device")) {
        GstElement *src = m_devices ? m_devices->createElement(s.param) : nullptr;
        GstElement *bin = gst_parse_bin_from_description(
            QStringLiteral("decodebin ! videoconvert ! videoscale ! videorate ! %1 ! %2").arg(caps, sinkDesc).toUtf8().constData(),
            TRUE, &err);
        if (!src || !bin) {
            qWarning() << "[source]" << busName(i) << "device unavailable" << s.param << (err ? err->message : "");
            if (src)
                gst_object_unref(src);
            if (bin)
                gst_object_unref(bin);
            g_clear_error(&err);
            s.error = true;
            s.restartAtMs = m_clock.elapsed() + 3000;
            return;
        }
        pipe = gst_pipeline_new(nullptr);
        gst_bin_add_many(GST_BIN(pipe), src, bin, nullptr);
        gst_element_link(src, bin);
        sinkHolder = pipe;
        s.detail = m_devices->displayName(s.param);
    } else if (s.kind == QLatin1String("file")) {
        pipe = gst_element_factory_make("playbin", nullptr);
        GstElement *vbin = gst_parse_bin_from_description(
            QStringLiteral("videoconvert ! videoscale ! videorate ! %1 ! %2").arg(caps, sinkDesc).toUtf8().constData(),
            TRUE, &err);
        GstElement *asink = gst_element_factory_make("fakesink", nullptr);
        const QByteArray uri = QUrl::fromLocalFile(s.param).toEncoded();
        g_object_set(pipe, "uri", uri.constData(), "video-sink", vbin, "audio-sink", asink, nullptr);
        sinkHolder = vbin;
        s.detail = QFileInfo(s.param).fileName();
    } else { // simulated test camera
        const QString label = QStringLiteral("%1 · %2").arg(busName(i), s.name).replace('"', ' ');
        const QString desc =
            QStringLiteral("videotestsrc is-live=true pattern=%1 ! video/x-raw,width=%2,height=%3,framerate=%4/1 "
                           "! textoverlay text=\"%5\" valignment=top halignment=left font-desc=\"Sans Bold %6\" "
                           "shaded-background=true ! videoconvert ! %7 ! %8")
                .arg(QLatin1String(kPatterns[i % 6]))
                .arg(m_size.width())
                .arg(m_size.height())
                .arg(m_fps)
                .arg(label)
                .arg(m_size.height() / 45)
                .arg(caps, sinkDesc);
        pipe = gst_parse_launch(desc.toUtf8().constData(), &err);
        sinkHolder = pipe;
        s.detail = QStringLiteral("videotestsrc");
    }

    if (!pipe || err) {
        qWarning() << "[source]" << busName(i) << "pipeline error" << (err ? err->message : "");
        g_clear_error(&err);
        if (pipe)
            gst_object_unref(pipe);
        s.error = true;
        s.restartAtMs = m_clock.elapsed() + 3000;
        return;
    }

    GstElement *sink = gst_bin_get_by_name(GST_BIN(sinkHolder), "sink");
    if (sink) {
        auto *ctx = new CallbackCtx{this, i, 0};
        {
            QMutexLocker l(&m_mx);
            ctx->generation = s.generation;
        }
        GstAppSinkCallbacks cbs{};
        cbs.new_sample = &SinkCallbacks::newSample;
        gst_app_sink_set_callbacks(GST_APP_SINK(sink), &cbs, ctx, [](gpointer p) { delete static_cast<CallbackCtx *>(p); });
        gst_object_unref(sink);
    }
    {
        QMutexLocker l(&m_mx);
        s.pipe = pipe;
    }
    if (gst_element_set_state(pipe, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE) {
        qWarning() << "[source]" << busName(i) << "failed to start";
        s.error = true;
    }
}

void SourceManager::onFrame(int i, quint64 generation, const QImage &img, const QString &fmt)
{
    QMutexLocker l(&m_mx);
    Slot &s = *m_slots[i];
    if (generation != s.generation)
        return;
    const qint64 now = m_clock.elapsed();
    s.frame = img;
    s.lastFrameMs = now;
    if (now - s.fpsWindowStart >= 1000) {
        s.measuredFps = s.framesThisSecond;
        s.framesThisSecond = 0;
        s.fpsWindowStart = now;
        s.format = QStringLiteral("%1 · %2p").arg(fmt).arg(s.measuredFps);
    }
    ++s.framesThisSecond;
}

void SourceManager::pollBuses()
{
    const qint64 now = m_clock.elapsed();
    for (int i = 0; i < kCameraSlots; ++i) {
        Slot &s = *m_slots[i];
        if (s.pipe) {
            GstBus *bus = gst_element_get_bus(s.pipe);
            while (GstMessage *msg = gst_bus_pop_filtered(bus, GstMessageType(GST_MESSAGE_ERROR | GST_MESSAGE_EOS))) {
                if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
                    // Media files loop, like a media player in a hardware switcher.
                    gst_element_seek_simple(s.pipe, GST_FORMAT_TIME,
                                            GstSeekFlags(GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT), 0);
                } else {
                    GError *e = nullptr;
                    gst_message_parse_error(msg, &e, nullptr);
                    qWarning() << "[source]" << busName(i) << "error:" << (e ? e->message : "?") << "— reconnecting in 2 s";
                    g_clear_error(&e);
                    s.error = true;
                    s.restartAtMs = now + 2000;
                }
                gst_message_unref(msg);
            }
            gst_object_unref(bus);
            if (s.error)
                teardownSlot(i);
        } else if (s.restartAtMs >= 0 && now >= s.restartAtMs && i < m_cameras) {
            buildSlot(i); // automatic reconnect
        }

        bool sig;
        {
            QMutexLocker l(&m_mx);
            const bool fresh = s.kind == QLatin1String("image") ? !s.frame.isNull()
                                                                : (s.lastFrameMs >= 0 && now - s.lastFrameMs < 1000);
            sig = i < m_cameras && fresh && !s.simulatedLoss && !s.error;
        }
        if (sig != s.lastSignal) {
            {
                QMutexLocker l(&m_mx);
                s.lastSignal = sig;
            }
            emitRow(i);
            emit sourceStatusChanged(i, sig);
        }
    }
}

SourceManager::Frame SourceManager::frame(int i)
{
    const qint64 ms = m_clock.elapsed();
    if (i >= kCameraSlots)
        return {renderGenerator(i, ms), true};
    {
        QMutexLocker l(&m_mx);
        Slot &s = *m_slots[i];
        const bool fresh = s.kind == QLatin1String("image") ? !s.frame.isNull()
                                                            : (s.lastFrameMs >= 0 && ms - s.lastFrameMs < 1000);
        if (i < m_cameras && fresh && !s.simulatedLoss && !s.error)
            return {s.frame, true};
    }
    // Never show a stale picture as if it were live (white paper 5.4).
    return {renderNoSignal(i, ms), false};
}

QImage SourceManager::renderNoSignal(int i, qint64 ms)
{
    QSize size;
    QString label, dev;
    const int phase = 1 + int((ms / 500) % 2);
    {
        QMutexLocker l(&m_mx);
        // The slate only changes when it blinks: render it twice a second, not every frame.
        if (m_slatePhase[i] == phase && m_slateCache[i].size() == m_size)
            return m_slateCache[i];
        size = m_size;
        label = m_noSignal;
        dev = m_slots[i]->detail;
    }
    QImage img(size, QImage::Format_RGB32);
    img.fill(QColor(11, 11, 11));
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(255, 255, 255, 10), size.height() / 25.0));
    for (int x = -size.height(); x < size.width(); x += size.height() / 9)
        p.drawLine(x, size.height(), x + size.height(), 0);
    const bool on = (ms / 500) % 2 == 0;
    QFont f(QStringLiteral("Sans"), -1, QFont::Bold);
    f.setPixelSize(size.height() / 8);
    p.setFont(f);
    p.setPen(on ? QColor(255, 59, 48) : QColor(153, 34, 24));
    p.drawText(QRect(0, 0, size.width(), size.height() * 52 / 100), Qt::AlignHCenter | Qt::AlignBottom, label);
    f.setPixelSize(size.height() / 18);
    f.setBold(false);
    p.setFont(f);
    p.setPen(QColor(170, 170, 170));
    p.drawText(QRect(0, size.height() * 56 / 100, size.width(), size.height() / 10), Qt::AlignHCenter | Qt::AlignTop,
               busName(i) + (dev.isEmpty() ? QString() : QStringLiteral(" · ") + dev));
    p.end();
    QMutexLocker l(&m_mx);
    m_slateCache[i] = img;
    m_slatePhase[i] = phase;
    return img;
}

QImage SourceManager::renderGenerator(int i, qint64 ms)
{
    QSize size;
    {
        QMutexLocker l(&m_mx);
        size = m_size;
        if (i == kSourceBars && !m_bars.isNull())
            return m_bars;
    }
    QImage img(size, QImage::Format_RGB32);
    const int w = size.width(), h = size.height();
    QPainter p(&img);
    if (i == kSourceBlack || i == kSourceSuperSource) { // SSRC is composed by the Compositor
        img.fill(Qt::black); // cheap: a single memset
    } else if (i == kSourceBars) {
        const QColor top[] = {0xbfbfbf, 0xbfbf00, 0x00bfbf, 0x00bf00, 0xbf00bf, 0xbf0000, 0x0000bf};
        const QColor mid[] = {0x0000bf, 0x131313, 0xbf00bf, 0x131313, 0x00bfbf, 0x131313, 0xbfbfbf};
        const double bw = w / 7.0;
        for (int k = 0; k < 7; ++k) {
            p.fillRect(QRectF(k * bw, 0, bw + 1, h * 0.67), top[k]);
            p.fillRect(QRectF(k * bw, h * 0.67, bw + 1, h * 0.08), mid[k]);
        }
        p.fillRect(QRectF(0, h * 0.75, bw * 1.25, h), QColor(0x00214c));
        p.fillRect(QRectF(bw * 1.25, h * 0.75, bw * 1.25, h), Qt::white);
        p.fillRect(QRectF(bw * 2.5, h * 0.75, bw * 1.25, h), QColor(0x32006a));
        p.fillRect(QRectF(bw * 3.75, h * 0.75, w, h), QColor(0x131313));
        p.end();
        QMutexLocker l(&m_mx);
        m_bars = img;
        return img;
    } else { // MP1: built-in "starting soon" loop, animated at 15 fps
        QString title, sub;
        {
            QMutexLocker l(&m_mx);
            if (ms - m_mp1At < 66 && m_mp1Cache.size() == m_size)
                return m_mp1Cache;
            title = m_mp1Title;
            sub = m_mp1Subtitle;
        }
        QLinearGradient g(0, 0, 0, h);
        g.setColorAt(0, QColor(12, 15, 26));
        g.setColorAt(1, QColor(5, 6, 10));
        p.fillRect(img.rect(), g);
        p.setRenderHint(QPainter::Antialiasing);
        const double t = ms / 1000.0;
        // Tilde Switcher mark: two RGB tildes that ripple gently.
        const double mw = h * 0.36, x0 = (w - mw) / 2.0, amp = h * 0.045;
        QLinearGradient rgb(x0, 0, x0 + mw, 0);
        rgb.setColorAt(0.0, QColor(0xff2a3c)); rgb.setColorAt(0.2, QColor(0xff2a3c));
        rgb.setColorAt(0.36, QColor(0xffc21a)); rgb.setColorAt(0.5, QColor(0x1fe06c));
        rgb.setColorAt(0.64, QColor(0x12d0d6)); rgb.setColorAt(0.8, QColor(0x2a7cff)); rgb.setColorAt(1.0, QColor(0x2a7cff));
        p.setPen(QPen(QBrush(rgb), h * 0.032, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        for (int k = 0; k < 2; ++k) {
            const double cy = h * (0.36 + k * 0.105);
            QPainterPath path;
            for (int i = 0; i <= 48; ++i) {
                const double u = i / 48.0;
                const double y = cy - amp * std::sin(u * 2 * std::numbers::pi + 0.35 * std::sin(t * 1.6 + k * 0.8));
                if (i == 0) path.moveTo(x0 + u * mw, y); else path.lineTo(x0 + u * mw, y);
            }
            p.drawPath(path);
        }
        QFont f(QStringLiteral("Sans"), -1, QFont::Bold);
        f.setPixelSize(h / 14);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(QRect(0, int(h * 0.70), w, h / 10), Qt::AlignCenter, title);
        f.setBold(false);
        f.setPixelSize(h / 26);
        p.setFont(f);
        p.setPen(QColor(170, 170, 187));
        p.drawText(QRect(0, int(h * 0.80), w, h / 12), Qt::AlignCenter,
                   sub + QString(1 + int(t * 2) % 3, QLatin1Char('.')));
        p.end();
        QMutexLocker l(&m_mx);
        m_mp1Cache = img;
        m_mp1At = ms;
    }
    return img;
}

} // namespace vas
