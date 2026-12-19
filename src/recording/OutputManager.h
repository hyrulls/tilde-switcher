// SPDX-License-Identifier: GPL-3.0-or-later
// Recording Engine, Streaming Engine and Virtual Camera Engine
// (white paper 4.4 modules 14–16, section 3.3).
#pragma once

#include <QObject>
#include <QPointer>
#include <QSize>
#include <QTimer>
#include <QVariantList>

#include "OutputSession.h"

namespace vas {

class FrameHub;
class AudioEngine;


class OutputManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged)
    Q_PROPERTY(bool recordingStopping READ recordingStopping NOTIFY recordingChanged)
    Q_PROPERTY(qint64 recordingElapsedMs READ recordingElapsedMs NOTIFY tick)
    Q_PROPERTY(qint64 recordingBytes READ recordingBytes NOTIFY tick)
    Q_PROPERTY(QString recordingFile READ recordingFile NOTIFY recordingChanged)
    Q_PROPERTY(QString recordingFolder READ recordingFolder WRITE setRecordingFolder NOTIFY settingsChanged)
    Q_PROPERTY(QString container READ container WRITE setContainer NOTIFY settingsChanged)
    Q_PROPERTY(int videoBitrateKbps READ videoBitrateKbps WRITE setVideoBitrateKbps NOTIFY settingsChanged)
    Q_PROPERTY(bool iso READ iso WRITE setIso NOTIFY settingsChanged)
    Q_PROPERTY(bool cleanFeedMain READ cleanFeedMain WRITE setCleanFeedMain NOTIFY settingsChanged)
    Q_PROPERTY(QVariantList recordings READ recordings NOTIFY recordingsChanged)

    Q_PROPERTY(QString streamState READ streamState NOTIFY streamChanged)
    Q_PROPERTY(QString streamProtocol READ streamProtocol WRITE setStreamProtocol NOTIFY settingsChanged)
    Q_PROPERTY(QString streamUrl READ streamUrl WRITE setStreamUrl NOTIFY settingsChanged)
    Q_PROPERTY(int streamBitrateKbps READ streamBitrateKbps WRITE setStreamBitrateKbps NOTIFY settingsChanged)
    Q_PROPERTY(qint64 streamElapsedMs READ streamElapsedMs NOTIFY tick)
    Q_PROPERTY(double streamKbps READ streamKbps NOTIFY tick)

    Q_PROPERTY(bool virtualCamera READ virtualCamera NOTIFY vcamChanged)
    Q_PROPERTY(bool virtualCameraAvailable READ virtualCameraAvailable NOTIFY vcamChanged)
    Q_PROPERTY(QString virtualCameraInfo READ virtualCameraInfo NOTIFY vcamChanged)
    Q_PROPERTY(bool virtualCameraNeedsDriver READ virtualCameraNeedsDriver NOTIFY vcamChanged)
    Q_PROPERTY(bool virtualCameraBusy READ virtualCameraBusy NOTIFY vcamChanged)
    Q_PROPERTY(bool virtualCameraFlip READ virtualCameraFlip WRITE setVirtualCameraFlip NOTIFY vcamChanged)
    Q_PROPERTY(bool virtualCameraWindows READ virtualCameraWindows CONSTANT)

    Q_PROPERTY(QString encoder READ encoder NOTIFY settingsChanged)
    Q_PROPERTY(bool hardwareEncoder READ hardwareEncoder NOTIFY settingsChanged)
    Q_PROPERTY(qint64 diskFreeBytes READ diskFreeBytes NOTIFY tick)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorOccurred)

public:
    OutputManager(FrameHub *hub, AudioEngine *audio, QObject *parent = nullptr);
    ~OutputManager() override;

    void configure(QSize size, int fps);
    void setAllowGplEncoders(bool v) { m_allowGpl = v; }

    Q_INVOKABLE bool startRecording();
    Q_INVOKABLE void stopRecording();
    Q_INVOKABLE bool startStreaming(const QString &key); // key is never stored
    Q_INVOKABLE void stopStreaming();
    Q_INVOKABLE bool setVirtualCameraEnabled(bool on);
    Q_INVOKABLE void installVirtualCameraDriver(); // Windows: bundled AkVirtualCamera, one UAC prompt
    Q_INVOKABLE void openRecordingFolder() const;
    Q_INVOKABLE void stopAll(); // safe shutdown

    bool recording() const;
    bool recordingStopping() const { return m_recStopping; }
    qint64 recordingElapsedMs() const;
    qint64 recordingBytes() const;
    QString recordingFile() const { return m_recFile; }
    QString recordingFolder() const { return m_folder; }
    void setRecordingFolder(const QString &f);
    QString container() const { return m_container; }
    void setContainer(const QString &c);
    int videoBitrateKbps() const { return m_recKbps; }
    void setVideoBitrateKbps(int k);
    bool iso() const { return m_iso; }
    void setIso(bool v);
    bool cleanFeedMain() const { return m_clean; }
    void setCleanFeedMain(bool v);
    QVariantList recordings() const { return m_recordings; }

    QString streamState() const { return m_streamState; }
    QString streamProtocol() const { return m_protocol; }
    void setStreamProtocol(const QString &p);
    QString streamUrl() const { return m_url; }
    void setStreamUrl(const QString &u);
    int streamBitrateKbps() const { return m_streamKbps; }
    void setStreamBitrateKbps(int k);
    qint64 streamElapsedMs() const;
    double streamKbps() const { return m_measuredKbps; }

    bool virtualCamera() const { return m_vcam != nullptr || m_akvActive; }
    bool virtualCameraAvailable() const { return !m_vcamDevice.isEmpty() || m_vcamNeedsDriver; }
    bool virtualCameraNeedsDriver() const { return m_vcamNeedsDriver; }
    bool virtualCameraBusy() const { return m_vcamBusy; }
    bool virtualCameraFlip() const { return m_vcamFlip; }
    void setVirtualCameraFlip(bool v);
    static bool useAkVirtualCamera();
    bool virtualCameraWindows() const { return useAkVirtualCamera(); }
    QString virtualCameraInfo() const { return m_vcamInfo; }

    QString encoder() const { return m_encoder; }
    bool hardwareEncoder() const { return m_hwEncoder; }
    qint64 diskFreeBytes() const { return m_diskFree; }
    QString lastError() const { return m_lastError; }

signals:
    void recordingChanged();
    void recordingsChanged();
    void streamChanged();
    void vcamChanged();
    void settingsChanged();
    void tick();
    void errorOccurred(const QString &message);
    void recordingSaved(const QString &file);

private:
    OutputSession *makeSession(const QString &name, const QString &tail, const QString &channel, bool audio, QSize size);
    void attach(OutputSession *s, const QString &channel, bool audio);
    void detach(OutputSession *s);
    void onTick();
    void detectVirtualCamera();
    void fail(const QString &msg);

    FrameHub *m_hub;
    AudioEngine *m_audio;
    QSize m_size{1280, 720};
    int m_fps = 30;
    bool m_allowGpl = false;
    QString m_encoder;
    bool m_hwEncoder = false;
    QString m_folder;
    QString m_container = QStringLiteral("mkv");
    int m_recKbps = 20000;
    bool m_iso = false;
    bool m_clean = false;

    QPointer<OutputSession> m_rec;
    QList<QPointer<OutputSession>> m_isoSessions;
    bool m_recStopping = false;
    QString m_recFile;
    QVariantList m_recordings;

    QPointer<OutputSession> m_stream;
    QString m_streamState = QStringLiteral("idle");
    QString m_protocol = QStringLiteral("rtmp");
    QString m_url = QStringLiteral("rtmp://a.rtmp.youtube.com/live2");
    int m_streamKbps = 6000;
    double m_measuredKbps = 0;
    quint64 m_lastNetBytes = 0;

    QPointer<OutputSession> m_vcam;
    class AkVirtualCamera *m_akv = nullptr;
    bool m_akvActive = false;
    int m_akvSink = -1;
    bool m_vcamNeedsDriver = false;
    bool m_vcamBusy = false;
    bool m_vcamFlip = false;
    void startAkVirtualCamera();
    void stopAkVirtualCamera();
    QString m_vcamDevice;
    QString m_vcamInfo;

    QHash<OutputSession *, QList<int>> m_videoSinks;
    QHash<OutputSession *, int> m_audioSinks;
    QTimer m_timer;
    qint64 m_diskFree = 0;
    QString m_lastError;
};

} // namespace vas
