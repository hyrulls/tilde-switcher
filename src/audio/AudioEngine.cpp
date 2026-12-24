// SPDX-License-Identifier: GPL-3.0-or-later
#include "AudioEngine.h"
#include "capture/DeviceDiscovery.h"
#include "core/Types.h"

#include <QDebug>
#include <QVariantMap>
#include <algorithm>
#include <cmath>

#include <gst/app/gstappsink.h>
#include <gst/gst.h>

namespace vas {

namespace {
struct Default {
    const char *name, *desc, *sim;
    int follow;
};
// Simulated sources keep the mixer usable on a machine with no audio hardware.
const Default kDefaults[8] = {
    {"MIC 1", "Pengacara", "audiotestsrc is-live=true wave=pink-noise volume=0.02", -1},
    {"MIC 2", "Penceramah", "audiotestsrc is-live=true wave=pink-noise volume=0.03", -1},
    {"MIC 3", "Panel", "audiotestsrc is-live=true wave=pink-noise volume=0.015", -1},
    {"MIC 4", "Wayarles", "audiotestsrc is-live=true wave=pink-noise volume=0.01", -1},
    {"PC", "Audio komputer", "audiotestsrc is-live=true wave=sine freq=440 volume=0.05", -1},
    {"CAM1", "Audio kamera", "audiotestsrc is-live=true wave=red-noise volume=0.03", 0},
    {"CAM2", "Ambien dewan", "audiotestsrc is-live=true wave=red-noise volume=0.04", 1},
    {"MP1", "Media player", "audiotestsrc is-live=true wave=sine freq=660 volume=0.04", kSourceMP1},
};

AudioEngine::Channel makeDefault(int i)
{
    AudioEngine::Channel c;
    c.name = QString::fromLatin1(kDefaults[i].name);
    c.desc = QString::fromUtf8(kDefaults[i].desc);
    c.follow = kDefaults[i].follow;
    // Microphones 1–3 speak for CAM1–CAM3 by default; camera channels for their own camera.
    c.camLink = i < 3 ? i : (kDefaults[i].follow >= 0 && kDefaults[i].follow < kCameraSlots ? kDefaults[i].follow : -1);
    if (i == 4 || i == 7)
        c.faderDb = -8;
    return c;
}

double peakFromLevel(const GstStructure *st, const char *field)
{
    double best = -90;
    const GValue *v = gst_structure_get_value(st, field);
    if (!v)
        return best;
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    if (G_VALUE_HOLDS(v, G_TYPE_VALUE_ARRAY)) {
        auto *arr = static_cast<GValueArray *>(g_value_get_boxed(v));
        for (guint k = 0; arr && k < arr->n_values; ++k)
            best = std::max(best, g_value_get_double(g_value_array_get_nth(arr, k)));
    }
    G_GNUC_END_IGNORE_DEPRECATIONS
    return std::max(best, -90.0);
}
} // namespace

struct AudioSinkCb {
    static GstFlowReturn sample(GstAppSink *sink, gpointer user)
    {
        auto *self = static_cast<AudioEngine *>(user);
        GstSample *s = gst_app_sink_pull_sample(sink);
        if (!s)
            return GST_FLOW_OK;
        GstBuffer *buf = gst_sample_get_buffer(s);
        QMutexLocker l(&self->m_sinkMx);
        for (const auto &fn : std::as_const(self->m_sinks))
            fn(buf);
        gst_sample_unref(s);
        return GST_FLOW_OK;
    }
};

AudioEngine::AudioEngine(DeviceDiscovery *devices, QObject *parent) : QAbstractListModel(parent), m_devices(devices)
{
    for (int i = 0; i < 8; ++i)
        m_ch.append(makeDefault(i));
    m_clock.start();
    connect(&m_poll, &QTimer::timeout, this, &AudioEngine::poll);
}

AudioEngine::~AudioEngine() { stop(); }

int AudioEngine::rowCount(const QModelIndex &p) const { return p.isValid() ? 0 : m_ch.size(); }

QHash<int, QByteArray> AudioEngine::roleNames() const
{
    return {{NameRole, "name"},         {DescRole, "desc"},       {SourceKindRole, "sourceKind"},
            {SourceParamRole, "sourceParam"}, {FollowRole, "follow"}, {GainRole, "gainDb"},
            {FaderRole, "faderDb"},     {MuteRole, "mute"},       {SoloRole, "solo"},
            {ModeRole, "mode"},         {EqLowRole, "eqLow"},     {EqMidRole, "eqMid"},
            {EqHighRole, "eqHigh"},     {CompOnRole, "compOn"},   {CompThrRole, "compThr"},
            {CompRatioRole, "compRatio"}, {GateOnRole, "gateOn"}, {GateThrRole, "gateThr"},
            {DelayRole, "delayMs"},     {RoutePgmRole, "routePgm"}, {RouteMonRole, "routeMon"},
            {LevelRole, "levelDb"},     {PeakRole, "peakDb"},     {ClipRole, "clip"},
            {ActiveRole, "active"},     {CamLinkRole, "camLink"}};
}

QVariant AudioEngine::data(const QModelIndex &idx, int role) const
{
    if (!idx.isValid() || idx.row() >= m_ch.size())
        return {};
    const Channel &c = m_ch[idx.row()];
    switch (role) {
    case NameRole: return c.name;
    case DescRole: return c.desc;
    case SourceKindRole: return c.sourceKind;
    case SourceParamRole: return c.sourceParam;
    case FollowRole: return c.follow;
    case GainRole: return c.gainDb;
    case FaderRole: return c.faderDb;
    case MuteRole: return c.mute;
    case SoloRole: return c.solo;
    case ModeRole: return c.mode;
    case EqLowRole: return c.eq[0];
    case EqMidRole: return c.eq[1];
    case EqHighRole: return c.eq[2];
    case CompOnRole: return c.compOn;
    case CompThrRole: return c.compThr;
    case CompRatioRole: return c.compRatio;
    case GateOnRole: return c.gateOn;
    case GateThrRole: return c.gateThr;
    case DelayRole: return c.delayMs;
    case RoutePgmRole: return c.routePgm;
    case RouteMonRole: return c.routeMon;
    case LevelRole: return c.levelDb;
    case PeakRole: return c.peakDb;
    case ClipRole: return c.clipUntil > m_clock.elapsed();
    case ActiveRole: return !c.mute && c.mode != QLatin1String("off") && c.afv > 0.001;
    case CamLinkRole: return c.camLink;
    }
    return {};
}

QVariantMap AudioEngine::channel(int ch) const
{
    QVariantMap m;
    if (ch < 0 || ch >= m_ch.size())
        return m;
    const auto names = roleNames();
    for (auto it = names.cbegin(); it != names.cend(); ++it)
        m.insert(QString::fromLatin1(it.value()), data(index(ch), it.key()));
    return m;
}

void AudioEngine::emitRow(int ch, const QList<int> &roles) { emit dataChanged(index(ch), index(ch), roles); }

GstElement *AudioEngine::el(const char *fmt, int ch) const
{
    if (!m_pipe)
        return nullptr;
    const QByteArray name = QByteArray(fmt) + QByteArray::number(ch);
    return gst_bin_get_by_name(GST_BIN(m_pipe), name.constData());
}

void AudioEngine::build()
{
    QString d;
    for (int i = 0; i < m_ch.size(); ++i) {
        const Channel &c = m_ch[i];
        QString src;
        if (c.sourceKind == QLatin1String("device"))
            src = QStringLiteral("queue name=devin%1").arg(i);
        else if (c.sourceKind == QLatin1String("silence"))
            src = QStringLiteral("audiotestsrc is-live=true wave=silence");
        else
            src = QString::fromLatin1(kDefaults[i].sim);
        d += QStringLiteral(
                 "%1 ! audioconvert ! audioresample ! audio/x-raw,format=F32LE,rate=48000,channels=2,layout=interleaved "
                 "! volume name=gain%2 ! equalizer-3bands name=eq%2 "
                 "! audiodynamic name=gate%2 mode=expander characteristics=soft-knee "
                 "! audiodynamic name=comp%2 mode=compressor characteristics=soft-knee "
                 "! queue name=dly%2 max-size-time=3000000000 max-size-buffers=0 max-size-bytes=0 "
                 "! volume name=fad%2 ! level name=lvl%2 interval=50000000 post-messages=true "
                 "! tee name=t%2 allow-not-linked=true "
                 "t%2. ! queue ! volume name=pg%2 ! pmix. "
                 "t%2. ! queue ! volume name=mon%2 ! mmix. ")
                 .arg(src)
                 .arg(i);
    }
    d += QStringLiteral(
        "audiomixer name=pmix ! volume name=master "
        "! audiodynamic name=limiter mode=compressor characteristics=hard-knee threshold=0.891 ratio=20 "
        "! level name=lvlm interval=50000000 post-messages=true ! tee name=mt "
        "mt. ! queue ! appsink name=masterout max-buffers=50 drop=true sync=false "
        "audiomixer name=mmix ! volume name=monvol ! queue ! autoaudiosink sync=false");

    GError *err = nullptr;
    m_pipe = gst_parse_launch(d.toUtf8().constData(), &err);
    if (err) {
        qWarning() << "[audio] pipeline:" << err->message;
        m_status = QString::fromUtf8(err->message);
        g_clear_error(&err);
    }
    if (!m_pipe)
        return;

    // Hardware inputs are created from the device monitor and linked in.
    for (int i = 0; i < m_ch.size(); ++i) {
        if (m_ch[i].sourceKind != QLatin1String("device"))
            continue;
        GstElement *in = el("devin", i);
        GstElement *src = m_devices ? m_devices->createElement(m_ch[i].sourceParam) : nullptr;
        if (!src) {
            qWarning() << "[audio] device missing for channel" << i + 1 << "— using silence";
            src = gst_element_factory_make("audiotestsrc", nullptr);
            g_object_set(src, "is-live", TRUE, "wave", 4 /*silence*/, nullptr);
        }
        gst_bin_add(GST_BIN(m_pipe), src);
        gst_element_link(src, in);
        gst_object_unref(in);
    }

    if (GstElement *sink = gst_bin_get_by_name(GST_BIN(m_pipe), "masterout")) {
        GstAppSinkCallbacks cbs{};
        cbs.new_sample = &AudioSinkCb::sample;
        gst_app_sink_set_callbacks(GST_APP_SINK(sink), &cbs, this, nullptr);
        gst_object_unref(sink);
    }

    for (int i = 0; i < m_ch.size(); ++i)
        apply(i);
    applyMonitor();
    applyMaster();
    if (gst_element_set_state(m_pipe, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
        m_status = QStringLiteral("start failed");
    else
        m_status = QStringLiteral("ok");
}

void AudioEngine::start()
{
    if (m_pipe)
        return;
    build();
    m_poll.start(40);
    emit runningChanged();
}

void AudioEngine::stop()
{
    m_poll.stop();
    if (m_pipe) {
        gst_element_set_state(m_pipe, GST_STATE_NULL);
        gst_object_unref(m_pipe);
        m_pipe = nullptr;
        emit runningChanged();
    }
}

void AudioEngine::apply(int i)
{
    if (!m_pipe)
        return;
    const Channel &c = m_ch[i];
    auto setD = [&](const char *el_, const char *prop, double v) {
        if (GstElement *e = el(el_, i)) {
            g_object_set(e, prop, v, nullptr);
            gst_object_unref(e);
        }
    };
    auto setF = [&](const char *el_, const char *prop, float v) {
        if (GstElement *e = el(el_, i)) {
            g_object_set(e, prop, v, nullptr);
            gst_object_unref(e);
        }
    };
    setD("gain", "volume", dbToLin(c.gainDb));
    setD("eq", "band0", c.eq[0]);
    setD("eq", "band1", c.eq[1]);
    setD("eq", "band2", c.eq[2]);
    setF("gate", "threshold", float(dbToLin(c.gateThr)));
    setF("gate", "ratio", c.gateOn ? 10.0f : 1.0f);
    setF("comp", "threshold", float(dbToLin(c.compThr)));
    setF("comp", "ratio", c.compOn ? float(1.0 / c.compRatio) : 1.0f);
    if (GstElement *q = el("dly", i)) {
        g_object_set(q, "min-threshold-time", guint64(c.delayMs) * GST_MSECOND, nullptr);
        gst_object_unref(q);
    }
    const bool live = !c.mute && c.mode != QLatin1String("off");
    const double afv = c.mode == QLatin1String("afv") ? c.afv : 1.0;
    setD("fad", "volume", live && c.faderDb > -59.5 ? std::min(10.0, dbToLin(c.faderDb) * afv) : 0.0);
    setD("pg", "volume", c.routePgm ? 1.0 : 0.0);
}

void AudioEngine::applyMonitor()
{
    const bool solo = anySolo();
    for (int i = 0; i < m_ch.size(); ++i) {
        if (GstElement *e = el("mon", i)) {
            const double v = solo ? (m_ch[i].solo ? 1.0 : 0.0) : (m_ch[i].routeMon ? 1.0 : 0.0);
            g_object_set(e, "volume", v, nullptr);
            gst_object_unref(e);
        }
    }
}

void AudioEngine::applyMaster()
{
    if (!m_pipe)
        return;
    if (GstElement *e = gst_bin_get_by_name(GST_BIN(m_pipe), "master")) {
        g_object_set(e, "volume", m_masterFader > -59.5 ? dbToLin(m_masterFader) : 0.0, "mute", gboolean(m_masterMute), nullptr);
        gst_object_unref(e);
    }
}

bool AudioEngine::anySolo() const
{
    return std::any_of(m_ch.cbegin(), m_ch.cend(), [](const Channel &c) { return c.solo; });
}

// std::clamp passes NaN straight through; a NaN gain or EQ value would be saved and
// rejected by GStreamer. Non-finite input falls back to the safe end of the range.
static double fclamp(double v, double lo, double hi, double fallback)
{
    return std::isfinite(v) ? std::clamp(v, lo, hi) : fallback;
}

void AudioEngine::setParam(int ch, const QString &k, const QVariant &v)
{
    if (ch < 0 || ch >= m_ch.size())
        return;
    Channel &c = m_ch[ch];
    if (k == QLatin1String("gainDb")) c.gainDb = fclamp(v.toDouble(), -20.0, 20.0, 0.0);
    else if (k == QLatin1String("faderDb")) c.faderDb = fclamp(v.toDouble(), -60.0, 10.0, -60.0);
    else if (k == QLatin1String("mute")) c.mute = v.toBool();
    else if (k == QLatin1String("solo")) c.solo = v.toBool();
    else if (k == QLatin1String("mode")) {
        const QString m = v.toString();
        if (m == QLatin1String("on") || m == QLatin1String("off") || (m == QLatin1String("afv") && c.follow >= 0))
            c.mode = m;
    } else if (k == QLatin1String("eqLow")) c.eq[0] = fclamp(v.toDouble(), -12.0, 12.0, 0.0);
    else if (k == QLatin1String("eqMid")) c.eq[1] = fclamp(v.toDouble(), -12.0, 12.0, 0.0);
    else if (k == QLatin1String("eqHigh")) c.eq[2] = fclamp(v.toDouble(), -12.0, 12.0, 0.0);
    else if (k == QLatin1String("compOn")) c.compOn = v.toBool();
    else if (k == QLatin1String("compThr")) c.compThr = fclamp(v.toDouble(), -40.0, 0.0, 0.0);
    else if (k == QLatin1String("compRatio")) c.compRatio = fclamp(v.toDouble(), 1.0, 10.0, 1.0);
    else if (k == QLatin1String("gateOn")) c.gateOn = v.toBool();
    else if (k == QLatin1String("gateThr")) c.gateThr = fclamp(v.toDouble(), -80.0, -20.0, -80.0);
    else if (k == QLatin1String("delayMs")) c.delayMs = std::clamp(v.toInt(), 0, 500);
    else if (k == QLatin1String("routePgm")) c.routePgm = v.toBool();
    else if (k == QLatin1String("routeMon")) c.routeMon = v.toBool();
    else if (k == QLatin1String("name")) c.name = v.toString().left(12);
    else if (k == QLatin1String("camLink")) c.camLink = std::clamp(v.toInt(), -1, kCameraSlots - 1);
    else return;
    apply(ch);
    if (k == QLatin1String("solo") || k == QLatin1String("routeMon")) {
        applyMonitor();
        emit masterChanged();
    }
    emitRow(ch);
    emit stateChanged();
}

void AudioEngine::cycleMode(int ch)
{
    if (ch < 0 || ch >= m_ch.size())
        return;
    const QStringList seq = m_ch[ch].follow >= 0 ? QStringList{"on", "afv", "off"} : QStringList{"on", "off"};
    setParam(ch, QStringLiteral("mode"), seq[(seq.indexOf(m_ch[ch].mode) + 1) % seq.size()]);
}

void AudioEngine::setSource(int ch, const QString &kind, const QString &param)
{
    if (ch < 0 || ch >= m_ch.size())
        return;
    m_ch[ch].sourceKind = kind;
    m_ch[ch].sourceParam = param;
    const bool wasRunning = running();
    stop(); // the graph is rebuilt; a short dropout is expected
    if (wasRunning)
        start();
    emitRow(ch);
    emit stateChanged();
}

void AudioEngine::resetChannel(int ch)
{
    if (ch < 0 || ch >= m_ch.size())
        return;
    const Channel old = m_ch[ch];
    m_ch[ch] = makeDefault(ch);
    m_ch[ch].sourceKind = old.sourceKind;
    m_ch[ch].sourceParam = old.sourceParam;
    apply(ch);
    applyMonitor();
    emitRow(ch);
    emit stateChanged();
}

void AudioEngine::independentAudio()
{
    for (int i = 0; i < m_ch.size(); ++i)
        if (m_ch[i].mode == QLatin1String("afv"))
            setParam(i, QStringLiteral("mode"), QStringLiteral("on"));
}

void AudioEngine::audioFollowVideo()
{
    for (int i = 0; i < m_ch.size(); ++i)
        if (m_ch[i].follow >= 0)
            setParam(i, QStringLiteral("mode"), QStringLiteral("afv"));
}

bool AudioEngine::isAudioFollowVideo() const
{
    return std::all_of(m_ch.cbegin(), m_ch.cend(),
                       [](const Channel &c) { return c.follow < 0 || c.mode == QLatin1String("afv"); });
}

void AudioEngine::updateAfv(int program, int preview, double pos)
{
    for (int i = 0; i < m_ch.size(); ++i) {
        Channel &c = m_ch[i];
        if (c.follow < 0)
            continue;
        double g = c.follow == program ? 1.0 : 0.0;
        if (pos > 0) { // equal-gain crossfade during the transition
            if (c.follow == program)
                g = 1.0 - pos;
            else if (c.follow == preview)
                g = pos;
        }
        if (std::abs(g - c.afv) > 1e-4) {
            c.afv = g;
            if (c.mode == QLatin1String("afv"))
                apply(i);
        }
    }
}

void AudioEngine::setMasterFaderDb(double db)
{
    m_masterFader = fclamp(db, -60.0, 10.0, 0.0);
    applyMaster();
    emit masterChanged();
    emit stateChanged();
}

void AudioEngine::setMasterMute(bool m)
{
    m_masterMute = m;
    applyMaster();
    emit masterChanged();
}

int AudioEngine::addMasterSink(AudioSink sink)
{
    QMutexLocker l(&m_sinkMx);
    m_sinks.insert(++m_nextSink, std::move(sink));
    return m_nextSink;
}

void AudioEngine::removeMasterSink(int id)
{
    QMutexLocker l(&m_sinkMx);
    m_sinks.remove(id);
}

void AudioEngine::poll()
{
    const qint64 now = m_clock.elapsed();
    if (!m_pipe) {
        if (m_restartAt >= 0 && now >= m_restartAt) {
            m_restartAt = -1;
            start();
        }
        return;
    }
    bool meters = false;
    GstBus *bus = gst_element_get_bus(m_pipe);
    while (GstMessage *msg = gst_bus_pop(bus)) {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ELEMENT) {
            const GstStructure *st = gst_message_get_structure(msg);
            if (st && gst_structure_has_name(st, "level")) {
                const QByteArray src = GST_OBJECT_NAME(GST_MESSAGE_SRC(msg));
                const double peak = peakFromLevel(st, "peak");
                if (src == "lvlm") {
                    m_masterLevel = peak > m_masterLevel ? peak : std::max(peak, m_masterLevel - 1.3);
                    if (peak > m_masterPeak || now - m_masterPeakAt > 1500) {
                        m_masterPeak = peak;
                        m_masterPeakAt = now;
                    }
                    if (peak > -1.0)
                        m_masterClipUntil = now + 1000;
                    meters = true;
                } else if (src.startsWith("lvl")) {
                    const int i = src.mid(3).toInt();
                    if (i >= 0 && i < m_ch.size()) {
                        Channel &c = m_ch[i];
                        c.levelDb = peak > c.levelDb ? peak : std::max(peak, c.levelDb - 1.3);
                        if (peak > c.peakDb || now - c.peakAt > 1500) {
                            c.peakDb = peak;
                            c.peakAt = now;
                        }
                        if (peak > -0.5)
                            c.clipUntil = now + 1000;
                        emitRow(i, {LevelRole, PeakRole, ClipRole, ActiveRole});
                    }
                }
            }
        } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
            GError *e = nullptr;
            gst_message_parse_error(msg, &e, nullptr);
            qWarning() << "[audio] error:" << (e ? e->message : "?") << "— restarting audio in 2 s";
            m_status = e ? QString::fromUtf8(e->message) : QStringLiteral("error");
            g_clear_error(&e);
            m_restartAt = now + 2000;
        }
        gst_message_unref(msg);
    }
    gst_object_unref(bus);
    if (meters)
        emit metersChanged();
    if (m_restartAt >= 0) {
        stop();
        m_poll.start(200); // keep polling to restart
    }
}

QVariantList AudioEngine::saveState() const
{
    QVariantList l;
    for (const Channel &c : m_ch)
        l.append(QVariantMap{{"name", c.name},       {"sourceKind", c.sourceKind}, {"sourceParam", c.sourceParam},
                             {"gainDb", c.gainDb},   {"faderDb", c.faderDb},       {"mute", c.mute},
                             {"mode", c.mode},       {"eqLow", c.eq[0]},           {"eqMid", c.eq[1]},
                             {"eqHigh", c.eq[2]},    {"compOn", c.compOn},         {"compThr", c.compThr},
                             {"compRatio", c.compRatio}, {"gateOn", c.gateOn},     {"gateThr", c.gateThr},
                             {"delayMs", c.delayMs}, {"routePgm", c.routePgm},     {"routeMon", c.routeMon},
                             {"camLink", c.camLink},
                             {"master", m_masterFader}});
    return l;
}

void AudioEngine::restoreState(const QVariantList &state)
{
    for (int i = 0; i < std::min<int>(state.size(), m_ch.size()); ++i) {
        const QVariantMap m = state[i].toMap();
        Channel &c = m_ch[i];
        c.name = m.value("name", c.name).toString();
        c.sourceKind = m.value("sourceKind", c.sourceKind).toString();
        c.sourceParam = m.value("sourceParam").toString();
        // Saved settings may be hand-edited, damaged or from another version: keep every
        // value inside the same ranges the controls allow.
        c.gainDb = fclamp(m.value("gainDb", c.gainDb).toDouble(), -20.0, 20.0, 0.0);
        c.faderDb = fclamp(m.value("faderDb", c.faderDb).toDouble(), -60.0, 10.0, 0.0);
        c.mute = m.value("mute", c.mute).toBool();
        const QString mode = m.value("mode", c.mode).toString();
        if (mode == QLatin1String("on") || mode == QLatin1String("off") || (mode == QLatin1String("afv") && c.follow >= 0))
            c.mode = mode;
        c.eq[0] = fclamp(m.value("eqLow").toDouble(), -12.0, 12.0, 0.0);
        c.eq[1] = fclamp(m.value("eqMid").toDouble(), -12.0, 12.0, 0.0);
        c.eq[2] = fclamp(m.value("eqHigh").toDouble(), -12.0, 12.0, 0.0);
        c.compOn = m.value("compOn", c.compOn).toBool();
        c.compThr = fclamp(m.value("compThr", c.compThr).toDouble(), -40.0, 0.0, -18.0);
        c.compRatio = fclamp(m.value("compRatio", c.compRatio).toDouble(), 1.0, 10.0, 3.0);
        c.gateOn = m.value("gateOn", c.gateOn).toBool();
        c.gateThr = fclamp(m.value("gateThr", c.gateThr).toDouble(), -80.0, -20.0, -50.0);
        c.delayMs = std::clamp(m.value("delayMs").toInt(), 0, 500);
        c.routePgm = m.value("routePgm", true).toBool();
        c.routeMon = m.value("routeMon", true).toBool();
        c.camLink = std::clamp(m.value("camLink", c.camLink).toInt(), -1, kCameraSlots - 1);
        c.name = c.name.left(12);
        if (i == 0)
            m_masterFader = fclamp(m.value("master", 0.0).toDouble(), -60.0, 10.0, 0.0);
    }
    beginResetModel();
    endResetModel();
}

int AudioEngine::talkingMask(double thresholdDb) const
{
    int mask = 0;
    for (const Channel &c : m_ch) {
        const bool live = !c.mute && c.mode != QLatin1String("off") && c.afv > 0.001 && c.faderDb > -59.5;
        if (live && c.camLink >= 0 && c.camLink < kCameraSlots && c.levelDb > thresholdDb)
            mask |= 1 << c.camLink;
    }
    return mask;
}

} // namespace vas
