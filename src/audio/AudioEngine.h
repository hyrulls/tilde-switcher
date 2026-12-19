// SPDX-License-Identifier: GPL-3.0-or-later
// Audio Capture + Audio Mixer + Audio DSP (white paper 4.4 modules 11–13).
//
// Per channel (8 logical channels):
//   source → convert/resample (48 kHz F32 stereo) → gain → 3-band EQ → gate
//   → compressor → delay → fader (mute/AFV) → level meter → tee
//        ├─ program route → Program mixer → master fader → limiter (−1 dBFS)
//        │                   → master meter → recording/streaming feed
//        └─ monitor route → Monitor mixer (solo / PFL) → headphones
#pragma once

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QMutex>
#include <QTimer>
#include <functional>

typedef struct _GstElement GstElement;
typedef struct _GstBuffer GstBuffer;

namespace vas {

class DeviceDiscovery;

class AudioEngine : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(double masterFaderDb READ masterFaderDb WRITE setMasterFaderDb NOTIFY masterChanged)
    Q_PROPERTY(bool masterMute READ masterMute WRITE setMasterMute NOTIFY masterChanged)
    Q_PROPERTY(double masterLevelDb READ masterLevelDb NOTIFY metersChanged)
    Q_PROPERTY(double masterPeakDb READ masterPeakDb NOTIFY metersChanged)
    Q_PROPERTY(bool masterClip READ masterClip NOTIFY metersChanged)
    Q_PROPERTY(bool anySolo READ anySolo NOTIFY masterChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString status READ status NOTIFY runningChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        DescRole,
        SourceKindRole,
        SourceParamRole,
        FollowRole,
        GainRole,
        FaderRole,
        MuteRole,
        SoloRole,
        ModeRole,
        EqLowRole,
        EqMidRole,
        EqHighRole,
        CompOnRole,
        CompThrRole,
        CompRatioRole,
        GateOnRole,
        GateThrRole,
        DelayRole,
        RoutePgmRole,
        RouteMonRole,
        LevelRole,
        PeakRole,
        ClipRole,
        ActiveRole,
        CamLinkRole,
    };

    struct Channel {
        QString name, desc;
        QString sourceKind = QStringLiteral("sim"); // sim | device | silence
        QString sourceParam;
        int follow = -1;             // switcher source for AFV
        int camLink = -1;            // camera this channel "speaks for" (SuperSource highlight)
        double gainDb = 0, faderDb = 0;
        bool mute = false, solo = false;
        QString mode = QStringLiteral("on"); // on | afv | off
        double eq[3] = {0, 0, 0};
        bool compOn = true;
        double compThr = -18, compRatio = 4;
        bool gateOn = false;
        double gateThr = -50;
        int delayMs = 0;
        bool routePgm = true, routeMon = true;
        double levelDb = -90, peakDb = -90;
        qint64 peakAt = 0, clipUntil = 0;
        double afv = 1.0;
    };

    using AudioSink = std::function<void(GstBuffer *)>;

    explicit AudioEngine(DeviceDiscovery *devices, QObject *parent = nullptr);
    ~AudioEngine() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void setParam(int ch, const QString &key, const QVariant &value);
    Q_INVOKABLE void cycleMode(int ch);
    Q_INVOKABLE void setSource(int ch, const QString &kind, const QString &param);
    Q_INVOKABLE void resetChannel(int ch);
    Q_INVOKABLE void independentAudio();     // all ON — mics never drop
    Q_INVOKABLE void audioFollowVideo();     // camera channels follow Program
    Q_INVOKABLE bool isAudioFollowVideo() const;
    Q_INVOKABLE QVariantMap channel(int ch) const;

    void start();
    void stop();
    void updateAfv(int program, int preview, double position);
    int addMasterSink(AudioSink sink);
    void removeMasterSink(int id);
    QVariantList saveState() const;
    // Bit per switcher source whose linked channel is live and above `thresholdDb`.
    int talkingMask(double thresholdDb = -32.0) const;
    void restoreState(const QVariantList &state);

    double masterFaderDb() const { return m_masterFader; }
    void setMasterFaderDb(double db);
    bool masterMute() const { return m_masterMute; }
    void setMasterMute(bool m);
    double masterLevelDb() const { return m_masterLevel; }
    double masterPeakDb() const { return m_masterPeak; }
    bool masterClip() const { return m_masterClipUntil > m_clock.elapsed(); }
    bool anySolo() const;
    bool running() const { return m_pipe != nullptr; }
    QString status() const { return m_status; }

signals:
    void masterChanged();
    void metersChanged();
    void runningChanged();
    void stateChanged(); // persisted settings changed

private:
    void build();
    void apply(int ch);
    void applyMonitor();
    void applyMaster();
    void poll();
    GstElement *el(const char *fmt, int ch) const;
    void emitRow(int ch, const QList<int> &roles = {});

    DeviceDiscovery *m_devices;
    QList<Channel> m_ch;
    GstElement *m_pipe = nullptr;
    QTimer m_poll;
    QElapsedTimer m_clock;
    double m_masterFader = 0;
    bool m_masterMute = false;
    double m_masterLevel = -90, m_masterPeak = -90;
    qint64 m_masterPeakAt = 0, m_masterClipUntil = 0;
    qint64 m_restartAt = -1;
    QString m_status;
    mutable QMutex m_sinkMx;
    QHash<int, AudioSink> m_sinks;
    int m_nextSink = 0;

    friend struct AudioSinkCb;
};

} // namespace vas
