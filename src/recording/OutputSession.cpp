// SPDX-License-Identifier: GPL-3.0-or-later
#include "OutputSession.h"

#include <QDebug>
#include <QImage>
#include <gst/app/gstappsrc.h>
#include <gst/gst.h>

namespace vas {

OutputSession::OutputSession(QString name, QString desc, QSize size, int fps, bool withAudio, QObject *parent)
    : QObject(parent), m_name(std::move(name)), m_desc(std::move(desc)), m_size(size), m_fps(fps), m_withAudio(withAudio)
{
    connect(&m_poll, &QTimer::timeout, this, &OutputSession::poll);
}

OutputSession::~OutputSession() { abort(); }

bool OutputSession::start(QString *error)
{
    GError *err = nullptr;
    GstElement *pipe = gst_parse_launch(m_desc.toUtf8().constData(), &err);
    if (!pipe || err) {
        if (error)
            *error = err ? QString::fromUtf8(err->message) : QStringLiteral("pipeline");
        g_clear_error(&err);
        if (pipe)
            gst_object_unref(pipe);
        m_state = State::Failed;
        return false;
    }
    GstElement *vsrc = gst_bin_get_by_name(GST_BIN(pipe), "vsrc");
    GstElement *asrc = m_withAudio ? gst_bin_get_by_name(GST_BIN(pipe), "asrc") : nullptr;
    if (vsrc) {
        GstCaps *caps = gst_caps_new_simple("video/x-raw", "format", G_TYPE_STRING, "BGRx", "width", G_TYPE_INT,
                                            m_size.width(), "height", G_TYPE_INT, m_size.height(), "framerate",
                                            GST_TYPE_FRACTION, m_fps, 1, nullptr);
        g_object_set(vsrc, "caps", caps, "is-live", TRUE, "format", GST_FORMAT_TIME, "do-timestamp", TRUE,
                     "max-bytes", guint64(m_size.width()) * m_size.height() * 4 * 4, nullptr);
        gst_caps_unref(caps);
    }
    if (asrc) {
        GstCaps *caps = gst_caps_new_simple("audio/x-raw", "format", G_TYPE_STRING, "F32LE", "rate", G_TYPE_INT, 48000,
                                            "channels", G_TYPE_INT, 2, "layout", G_TYPE_STRING, "interleaved", nullptr);
        g_object_set(asrc, "caps", caps, "is-live", TRUE, "format", GST_FORMAT_TIME, "do-timestamp", TRUE, nullptr);
        gst_caps_unref(caps);
    }
    if (gst_element_set_state(pipe, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE) {
        if (error)
            *error = QStringLiteral("Pipeline gagal dimulakan / pipeline failed to start");
        if (vsrc)
            gst_object_unref(vsrc);
        if (asrc)
            gst_object_unref(asrc);
        gst_element_set_state(pipe, GST_STATE_NULL);
        gst_object_unref(pipe);
        m_state = State::Failed;
        return false;
    }
    QMutexLocker l(&m_mx);
    m_pipe = pipe;
    m_vsrc = vsrc;
    m_asrc = asrc;
    m_state = State::Running;
    m_elapsed.start();
    m_poll.start(100);
    return true;
}

void OutputSession::pushVideo(const QImage &in)
{
    QMutexLocker l(&m_mx);
    if (m_state != State::Running || !m_vsrc || in.isNull())
        return;
    QImage img = in.size() == m_size ? in : in.scaled(m_size, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    if (img.format() != QImage::Format_RGB32)
        img = img.convertToFormat(QImage::Format_RGB32);
    const gsize bytes = gsize(img.bytesPerLine()) * img.height();
    GstBuffer *buf = gst_buffer_new_memdup(img.constBits(), bytes);
    gst_app_src_push_buffer(GST_APP_SRC(m_vsrc), buf); // takes ownership
}

void OutputSession::pushAudio(GstBuffer *in)
{
    QMutexLocker l(&m_mx);
    if (m_state != State::Running || !m_asrc)
        return;
    GstBuffer *buf = gst_buffer_copy(in);
    GST_BUFFER_PTS(buf) = GST_CLOCK_TIME_NONE; // re-stamped by appsrc (do-timestamp)
    GST_BUFFER_DTS(buf) = GST_CLOCK_TIME_NONE;
    gst_app_src_push_buffer(GST_APP_SRC(m_asrc), buf);
}

void OutputSession::stop()
{
    QMutexLocker l(&m_mx);
    if (m_state != State::Running)
        return;
    m_state = State::Stopping;
    m_stopping.start();
    if (m_vsrc)
        gst_app_src_end_of_stream(GST_APP_SRC(m_vsrc));
    if (m_asrc)
        gst_app_src_end_of_stream(GST_APP_SRC(m_asrc));
}

void OutputSession::abort()
{
    m_poll.stop();
    QMutexLocker l(&m_mx);
    if (m_vsrc)
        gst_object_unref(m_vsrc);
    if (m_asrc)
        gst_object_unref(m_asrc);
    m_vsrc = m_asrc = nullptr;
    if (m_pipe) {
        gst_element_set_state(m_pipe, GST_STATE_NULL);
        gst_object_unref(m_pipe);
        m_pipe = nullptr;
    }
}

quint64 OutputSession::networkBytes() const
{
    QMutexLocker l(&m_mx);
    if (!m_pipe)
        return 0;
    quint64 bytes = 0;
    GstElement *sink = gst_bin_get_by_name(GST_BIN(m_pipe), "netsink");
    if (!sink)
        return 0;
    if (g_object_class_find_property(G_OBJECT_GET_CLASS(sink), "stats")) {
        GstStructure *st = nullptr;
        g_object_get(sink, "stats", &st, nullptr);
        if (st) {
            for (const char *f : {"out-bytes-acked", "out-bytes-total", "bytes-sent-total", "bytes-sent"}) {
                guint64 v = 0;
                gint64 sv = 0;
                if (gst_structure_get_uint64(st, f, &v)) {
                    bytes = v;
                    break;
                }
                if (gst_structure_get_int64(st, f, &sv)) {
                    bytes = quint64(sv);
                    break;
                }
            }
            gst_structure_free(st);
        }
    }
    gst_object_unref(sink);
    return bytes;
}

void OutputSession::setFinished(bool ok, const QString &err)
{
    abort();
    {
        QMutexLocker l(&m_mx);
        m_state = ok ? State::Finished : State::Failed;
    }
    emit finished(ok, err);
}

void OutputSession::poll()
{
    GstElement *pipe;
    State st;
    {
        QMutexLocker l(&m_mx);
        pipe = m_pipe ? GST_ELEMENT(gst_object_ref(m_pipe)) : nullptr;
        st = m_state;
    }
    if (!pipe)
        return;
    GstBus *bus = gst_element_get_bus(pipe);
    bool eos = false;
    QString error;
    while (GstMessage *msg = gst_bus_pop_filtered(bus, GstMessageType(GST_MESSAGE_EOS | GST_MESSAGE_ERROR))) {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
            eos = true;
        } else {
            GError *e = nullptr;
            gst_message_parse_error(msg, &e, nullptr);
            error = e ? QString::fromUtf8(e->message) : QStringLiteral("error");
            g_clear_error(&e);
        }
        gst_message_unref(msg);
    }
    gst_object_unref(bus);
    gst_object_unref(pipe);

    if (!error.isEmpty()) {
        qWarning() << "[output]" << m_name << error;
        setFinished(false, error);
    } else if (eos) {
        setFinished(true, {});
    } else if (st == State::Stopping && m_stopping.elapsed() > 6000) {
        qWarning() << "[output]" << m_name << "EOS timeout — forcing stop";
        setFinished(true, {});
    }
}

// ---------------------------------------------------------------------------

static bool usable(const char *factory)
{
    GstElement *e = gst_element_factory_make(factory, nullptr);
    if (!e)
        return false;
    // Hardware encoders may be installed without a working device: probe it.
    const bool ok = gst_element_set_state(e, GST_STATE_READY) != GST_STATE_CHANGE_FAILURE;
    gst_element_set_state(e, GST_STATE_NULL);
    gst_object_unref(e);
    return ok;
}

QStringList EncoderSelector::availableHardware()
{
    QStringList out;
    for (const char *f : {"nvh264enc", "qsvh264enc", "vah264enc", "vaapih264enc", "amfh264enc", "mfh264enc"})
        if (usable(f))
            out << QString::fromLatin1(f);
    return out;
}

EncoderChoice EncoderSelector::h264(int kbps, int fps, bool allowGpl)
{
    const int gop = std::max(1, fps * 2);
    struct C {
        const char *f;
        const char *desc;
        bool hw;
    };
    // Tokens: {kbps} kilobits/s, {bps} bits/s, {gop} keyframe interval in frames.
    const C cands[] = {
        {"nvh264enc", "nvh264enc bitrate={kbps} gop-size={gop}", true},
        {"qsvh264enc", "qsvh264enc bitrate={kbps} gop-size={gop}", true},
        {"vah264enc", "vah264enc bitrate={kbps} key-int-max={gop}", true},
        {"vaapih264enc", "vaapih264enc bitrate={kbps} keyframe-period={gop}", true},
        {"amfh264enc", "amfh264enc bitrate={kbps} gop-size={gop}", true},
        {"mfh264enc", "mfh264enc bitrate={kbps} gop-size={gop} low-latency=true", true},
        {"openh264enc", "openh264enc bitrate={bps} complexity=low rate-control=bitrate gop-size={gop}", false},
        {"x264enc", "x264enc bitrate={kbps} speed-preset=veryfast tune=zerolatency key-int-max={gop}", false},
    };
    for (const C &c : cands) {
        if (QLatin1String(c.f) == QLatin1String("x264enc") && !allowGpl)
            continue; // GPL encoder only when the build/licence policy allows it
        if (!usable(c.f))
            continue;
        QString d = QString::fromLatin1(c.desc);
        d.replace(QLatin1String("{kbps}"), QString::number(kbps))
            .replace(QLatin1String("{bps}"), QString::number(qint64(kbps) * 1000))
            .replace(QLatin1String("{gop}"), QString::number(gop));
        return {QString::fromLatin1(c.f), d, c.hw};
    }
    return {};
}

QString EncoderSelector::aac(int bps)
{
    for (const char *f : {"avenc_aac", "voaacenc", "fdkaacenc"})
        if (usable(f))
            return QStringLiteral("%1 bitrate=%2").arg(QLatin1String(f)).arg(bps);
    return {};
}

} // namespace vas
