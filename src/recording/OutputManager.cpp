// SPDX-License-Identifier: GPL-3.0-or-later
#include "OutputManager.h"
#include "OutputSession.h"
#include "audio/AudioEngine.h"
#include "core/Types.h"
#include "video/FrameHub.h"

#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QUrl>

namespace vas {

namespace {
QString quoted(QString s) { return QLatin1Char('"') + s.replace(QLatin1Char('"'), QStringLiteral("\\\"")) + QLatin1Char('"'); }
} // namespace

OutputManager::OutputManager(FrameHub *hub, AudioEngine *audio, QObject *parent)
    : QObject(parent), m_hub(hub), m_audio(audio)
{
    m_folder = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (m_folder.isEmpty())
        m_folder = QDir::homePath();
    m_folder += QStringLiteral("/VirtualATEMStudio");
    connect(&m_timer, &QTimer::timeout, this, &OutputManager::onTick);
    m_timer.start(500);
    detectVirtualCamera();
}

OutputManager::~OutputManager()
{
    for (OutputSession *s : m_videoSinks.keys())
        detach(s);
}

void OutputManager::configure(QSize size, int fps)
{
    m_size = size;
    m_fps = fps;
    const EncoderChoice enc = EncoderSelector::h264(m_recKbps, fps, m_allowGpl);
    m_encoder = enc.element.isEmpty() ? QStringLiteral("—") : enc.element;
    m_hwEncoder = enc.hardware;
    emit settingsChanged();
}

void OutputManager::fail(const QString &msg)
{
    m_lastError = msg;
    qWarning() << "[output]" << msg;
    emit errorOccurred(msg);
}

void OutputManager::attach(OutputSession *s, const QString &channel, bool audio)
{
    QPointer<OutputSession> guard(s);
    m_videoSinks[s].append(m_hub->addSink(channel, [guard](const QImage &img) {
        if (guard)
            guard->pushVideo(img);
    }));
    if (audio && m_audio)
        m_audioSinks.insert(s, m_audio->addMasterSink([guard](GstBuffer *b) {
            if (guard)
                guard->pushAudio(b);
        }));
}

void OutputManager::detach(OutputSession *s)
{
    for (int id : m_videoSinks.take(s))
        m_hub->removeSink(id);
    if (m_audioSinks.contains(s) && m_audio)
        m_audio->removeMasterSink(m_audioSinks.take(s));
}

OutputSession *OutputManager::makeSession(const QString &name, const QString &tail, const QString &channel, bool audio,
                                          QSize size)
{
    const EncoderChoice enc = EncoderSelector::h264(name.startsWith(QLatin1String("stream")) ? m_streamKbps : m_recKbps,
                                                    m_fps, m_allowGpl);
    QString desc;
    if (tail.contains(QLatin1String("v4l2sink"))) {
        desc = QStringLiteral("appsrc name=vsrc ! queue leaky=downstream max-size-buffers=3 ! videoconvert ! %1").arg(tail);
    } else {
        if (enc.element.isEmpty()) {
            fail(QStringLiteral("Tiada encoder H.264 tersedia / no H.264 encoder available"));
            return nullptr;
        }
        desc = QStringLiteral("appsrc name=vsrc ! queue max-size-buffers=8 ! videoconvert ! video/x-raw,format=I420 ! %1 "
                              "! h264parse ! queue ! mux. ")
                   .arg(enc.description);
        if (audio) {
            const QString aenc = EncoderSelector::aac();
            if (aenc.isEmpty()) {
                fail(QStringLiteral("Tiada encoder AAC / no AAC encoder"));
                return nullptr;
            }
            desc += QStringLiteral("appsrc name=asrc ! queue ! audioconvert ! audioresample ! %1 ! aacparse ! queue ! mux. ")
                        .arg(aenc);
        }
        desc += tail;
    }
    auto *s = new OutputSession(name, desc, size, m_fps, audio, this);
    QString err;
    if (!s->start(&err)) {
        fail(QStringLiteral("%1: %2").arg(name, err));
        s->deleteLater();
        return nullptr;
    }
    attach(s, channel, audio);
    return s;
}

// ---- Recording -------------------------------------------------------------

bool OutputManager::startRecording()
{
    if (m_rec)
        return false;
    QDir().mkpath(m_folder);
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString ext = m_container == QLatin1String("mp4") ? QStringLiteral("mp4") : QStringLiteral("mkv");
    const QString mux = ext == QLatin1String("mp4") ? QStringLiteral("mp4mux name=mux fragment-duration=1000")
                                                    : QStringLiteral("matroskamux name=mux");
    m_recFile = QDir(m_folder).filePath(QStringLiteral("VAS_Program_%1.%2").arg(stamp, ext));
    const QString channel = m_clean ? QStringLiteral("clean") : QStringLiteral("program");
    m_rec = makeSession(QStringLiteral("recording"), QStringLiteral("%1 ! filesink location=%2").arg(mux, quoted(m_recFile)),
                        channel, true, m_size);
    if (!m_rec)
        return false;
    const QString file = m_recFile;
    connect(m_rec, &OutputSession::finished, this, [this, file](bool ok, const QString &err) {
        auto *s = qobject_cast<OutputSession *>(sender());
        const qint64 dur = s ? s->elapsedMs() : 0;
        detach(s);
        if (m_rec == s)
            m_rec = nullptr;
        if (s)
            s->deleteLater();
        m_recStopping = false;
        if (!ok)
            fail(err);
        const QFileInfo fi(file);
        if (fi.exists() && fi.size() > 0) {
            m_recordings.prepend(QVariantMap{{"file", file},
                                             {"name", fi.fileName()},
                                             {"bytes", fi.size()},
                                             {"durationMs", dur},
                                             {"time", QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))}});
            emit recordingsChanged();
            emit recordingSaved(file);
        }
        emit recordingChanged();
    });

    if (m_iso) {
        for (int i = 0; i < kCameraSlots; ++i) {
            const QString f = QDir(m_folder).filePath(QStringLiteral("VAS_%1_%2.mkv").arg(busName(i), stamp));
            if (auto *s = makeSession(QStringLiteral("iso%1").arg(i),
                                      QStringLiteral("matroskamux name=mux ! filesink location=%1").arg(quoted(f)),
                                      QStringLiteral("iso%1").arg(i), false, m_size)) {
                connect(s, &OutputSession::finished, this, [this, s](bool, const QString &) {
                    detach(s);
                    s->deleteLater();
                });
                m_isoSessions.append(s);
            }
        }
    }
    emit recordingChanged();
    return true;
}

void OutputManager::stopRecording()
{
    if (!m_rec)
        return;
    m_recStopping = true;
    m_rec->stop();
    for (auto &s : m_isoSessions)
        if (s)
            s->stop();
    m_isoSessions.clear();
    emit recordingChanged();
}

bool OutputManager::recording() const { return m_rec && m_rec->state() == OutputSession::State::Running; }
qint64 OutputManager::recordingElapsedMs() const { return m_rec ? m_rec->elapsedMs() : 0; }
qint64 OutputManager::recordingBytes() const { return m_rec ? QFileInfo(m_recFile).size() : 0; }

void OutputManager::openRecordingFolder() const
{
    QDir().mkpath(m_folder);
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_folder));
}

void OutputManager::setRecordingFolder(const QString &f)
{
    QString path = f.startsWith(QLatin1String("file:")) ? QUrl(f).toLocalFile() : f;
    if (path.isEmpty() || path == m_folder)
        return;
    m_folder = path;
    emit settingsChanged();
}
void OutputManager::setContainer(const QString &c)
{
    if (c != QLatin1String("mkv") && c != QLatin1String("mp4"))
        return;
    m_container = c;
    emit settingsChanged();
}
void OutputManager::setVideoBitrateKbps(int k)
{
    m_recKbps = std::clamp(k, 1000, 100000);
    emit settingsChanged();
}
void OutputManager::setIso(bool v)
{
    m_iso = v;
    emit settingsChanged();
}
void OutputManager::setCleanFeedMain(bool v)
{
    m_clean = v;
    emit settingsChanged();
}

// ---- Streaming -------------------------------------------------------------

bool OutputManager::startStreaming(const QString &key)
{
    if (m_stream)
        return false;
    QString target = m_url.trimmed();
    if (target.isEmpty()) {
        fail(QStringLiteral("URL pelayan kosong / server URL is empty"));
        return false;
    }
    QString tail;
    if (m_protocol == QLatin1String("srt")) {
        if (!key.isEmpty())
            target += (target.contains('?') ? QStringLiteral("&streamid=") : QStringLiteral("?streamid=")) + key;
        tail = QStringLiteral("mpegtsmux name=mux ! srtsink name=netsink uri=%1 wait-for-connection=false").arg(quoted(target));
    } else {
        if (!key.isEmpty())
            target = target.endsWith('/') ? target + key : target + QLatin1Char('/') + key;
        tail = QStringLiteral("flvmux name=mux streamable=true ! rtmp2sink name=netsink location=%1").arg(quoted(target));
    }
    m_streamState = QStringLiteral("connecting");
    emit streamChanged();
    const QString channel = m_clean ? QStringLiteral("clean") : QStringLiteral("program");
    m_stream = makeSession(QStringLiteral("stream"), tail, channel, true, m_size);
    if (!m_stream) {
        m_streamState = QStringLiteral("error");
        emit streamChanged();
        return false;
    }
    m_lastNetBytes = 0;
    connect(m_stream, &OutputSession::finished, this, [this](bool ok, const QString &err) {
        auto *s = qobject_cast<OutputSession *>(sender());
        detach(s);
        if (m_stream == s)
            m_stream = nullptr;
        if (s)
            s->deleteLater();
        m_streamState = ok ? QStringLiteral("idle") : QStringLiteral("error");
        m_measuredKbps = 0;
        if (!ok)
            fail(err);
        emit streamChanged();
    });
    return true;
}

void OutputManager::stopStreaming()
{
    if (m_stream)
        m_stream->stop();
}

qint64 OutputManager::streamElapsedMs() const { return m_stream ? m_stream->elapsedMs() : 0; }

void OutputManager::setStreamProtocol(const QString &p)
{
    if (p != QLatin1String("rtmp") && p != QLatin1String("srt"))
        return;
    m_protocol = p;
    emit settingsChanged();
}
void OutputManager::setStreamUrl(const QString &u)
{
    m_url = u;
    emit settingsChanged();
}
void OutputManager::setStreamBitrateKbps(int k)
{
    m_streamKbps = std::clamp(k, 500, 50000);
    emit settingsChanged();
}

// ---- Virtual camera --------------------------------------------------------

void OutputManager::detectVirtualCamera()
{
    m_vcamDevice.clear();
#ifdef Q_OS_LINUX
    const QDir sys(QStringLiteral("/sys/class/video4linux"));
    for (const QString &dev : sys.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QFile f(sys.filePath(dev + QStringLiteral("/name")));
        if (f.open(QIODevice::ReadOnly)) {
            const QString name = QString::fromUtf8(f.readAll()).trimmed();
            if (name.contains(QLatin1String("loopback"), Qt::CaseInsensitive) ||
                name.contains(QLatin1String("Virtual"), Qt::CaseInsensitive)) {
                m_vcamDevice = QStringLiteral("/dev/") + dev;
                m_vcamInfo = QStringLiteral("%1 (%2)").arg(m_vcamDevice, name);
                break;
            }
        }
    }
    if (m_vcamDevice.isEmpty())
        m_vcamInfo = QStringLiteral("v4l2loopback tidak dimuatkan: sudo modprobe v4l2loopback exclusive_caps=1 "
                                    "card_label=\"Virtual ATEM Studio\"");
#else
    m_vcamInfo = QStringLiteral("Kamera maya Windows memerlukan pemacu DirectShow/Media Foundation berasingan "
                                "(belum disertakan dalam versi ini).");
#endif
    emit vcamChanged();
}

bool OutputManager::setVirtualCameraEnabled(bool on)
{
    if (!on) {
        if (m_vcam) {
            detach(m_vcam);
            m_vcam->abort();
            m_vcam->deleteLater();
            m_vcam = nullptr;
        }
        emit vcamChanged();
        return true;
    }
    if (m_vcam)
        return true;
    detectVirtualCamera();
    if (m_vcamDevice.isEmpty()) {
        fail(m_vcamInfo);
        return false;
    }
    const QString channel = m_clean ? QStringLiteral("clean") : QStringLiteral("program");
    m_vcam = makeSession(QStringLiteral("vcam"),
                         QStringLiteral("video/x-raw,format=YUY2 ! v4l2sink device=%1 sync=false").arg(m_vcamDevice),
                         channel, false, m_size);
    emit vcamChanged();
    return m_vcam != nullptr;
}

// ---- housekeeping ----------------------------------------------------------

void OutputManager::onTick()
{
    const QStorageInfo st(QDir(m_folder).exists() ? m_folder : QDir::homePath());
    m_diskFree = st.bytesAvailable();
    if (m_stream) {
        const quint64 b = m_stream->networkBytes();
        if (b > 0) {
            m_measuredKbps = m_lastNetBytes ? (b - m_lastNetBytes) * 8.0 / 1000.0 / 0.5 : 0;
            m_lastNetBytes = b;
        }
        if (m_streamState == QLatin1String("connecting") && m_stream->elapsedMs() > 2500 &&
            m_stream->state() == OutputSession::State::Running) {
            m_streamState = QStringLiteral("live");
            emit streamChanged();
        }
    }
    emit tick();
}

void OutputManager::stopAll()
{
    stopRecording();
    stopStreaming();
    setVirtualCameraEnabled(false);
}

} // namespace vas
