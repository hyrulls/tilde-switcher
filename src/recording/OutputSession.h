// SPDX-License-Identifier: GPL-3.0-or-later
// One encoding pipeline fed by the compositor (video) and the mixer (audio):
// used for Program recording, ISO recording, streaming and the virtual camera.
// stop() sends EOS through the pipeline and waits for it to reach the sink so
// containers are finalised properly (white paper 5.8 / risk "Rakaman rosak").
#pragma once

#include <QElapsedTimer>
#include <QMutex>
#include <QObject>
#include <QSize>
#include <QTimer>

typedef struct _GstElement GstElement;
typedef struct _GstBuffer GstBuffer;
class QImage;

namespace vas {

class OutputSession : public QObject
{
    Q_OBJECT
public:
    enum class State { Idle, Running, Stopping, Finished, Failed };

    OutputSession(QString name, QString pipelineDescription, QSize size, int fps, bool withAudio,
                  QObject *parent = nullptr);
    ~OutputSession() override;

    bool start(QString *error);
    void stop();
    void abort();
    void pushVideo(const QImage &img);   // any thread
    void pushAudio(GstBuffer *buf);      // any thread, buffer is not consumed
    State state() const { return m_state; }
    QString name() const { return m_name; }
    qint64 elapsedMs() const { return m_elapsed.isValid() ? m_elapsed.elapsed() : 0; }
    quint64 networkBytes() const; // for streaming sinks that expose stats

signals:
    void finished(bool ok, const QString &error);

private:
    void poll();
    void setFinished(bool ok, const QString &err);

    QString m_name;
    QString m_desc;
    QSize m_size;
    int m_fps;
    bool m_withAudio;
    GstElement *m_pipe = nullptr;
    GstElement *m_vsrc = nullptr;
    GstElement *m_asrc = nullptr;
    mutable QMutex m_mx;
    State m_state = State::Idle;
    QTimer m_poll;
    QElapsedTimer m_elapsed;
    QElapsedTimer m_stopping;
};

// Picks the best available H.264/AAC encoders (hardware first) — white paper 6.3.
struct EncoderChoice {
    QString element;     // factory name
    QString description; // gst-launch fragment
    bool hardware = false;
};

class EncoderSelector
{
public:
    static EncoderChoice h264(int kbps, int fps, bool allowGpl);
    static QString aac(int bps = 160000);
    static QStringList availableHardware();
};

} // namespace vas
