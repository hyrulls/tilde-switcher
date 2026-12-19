// SPDX-License-Identifier: GPL-3.0-or-later
// Virtual Camera Engine for Windows (white paper 4.4 module 16).
//
// Uses AkVirtualCamera (GPL-3.0, DirectShow) — the same kind of driver as other
// broadcast tools — so Program appears as the camera "Virtual ATEM Studio" in
// Google Meet, Zoom, Teams and browsers.
//
//   install  : bundled NSIS installer, run once with administrator rights (/S)
//   device   : AkVCamManager load <ini>     (one UAC prompt, creates the camera)
//   streaming: AkVCamManager stream -f FPS VirtualATEMStudio RGB32 W H  ← raw frames on stdin
//
// The logic is platform-neutral (QProcess) so it is built and tested on Linux too,
// with a stand-in manager given by the VAS_AKVCAM_MANAGER environment variable.
#pragma once

#include <QImage>
#include <QMutex>
#include <QObject>
#include <QSize>
#include <QStringList>
#include <QThread>

class QProcess;

namespace vas {

class AkVCamWriter;

class AkVirtualCamera : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *kDeviceId = "VirtualATEMStudio";
    static constexpr const char *kDeviceName = "Virtual ATEM Studio";

    explicit AkVirtualCamera(QObject *parent = nullptr);
    ~AkVirtualCamera() override;

    static QString managerPath();        // AkVCamManager.exe, empty when the driver is missing
    static QString bundledInstaller();   // <app>/vcam/akvirtualcamera-setup.exe
    static QString settingsIni(QSize size, int fps, const QString &defaultFrame);
    static bool listContainsDevice(const QByteArray &devicesOutput);

    // Blocking helpers — call them from a worker thread (they may wait for UAC).
    static bool installDriver(QString *error);
    static bool ensureDevice(QSize size, int fps, QString *error);

    bool start(QSize size, int fps, bool flipVertical, QString *error);
    void stop();
    bool isRunning() const;
    void pushFrame(const QImage &img); // any thread; frames are dropped, never queued up

signals:
    void stopped(const QString &reason);

private:
    QThread m_thread;
    AkVCamWriter *m_writer = nullptr;
};

// Lives on its own thread: owns the AkVCamManager process and writes frames to its stdin.
class AkVCamWriter : public QObject
{
    Q_OBJECT
public:
    void offer(const QImage &img); // any thread

    mutable QMutex mx;
    bool running = false;

public slots:
    void open(const QString &program, const QStringList &args, QSize size, bool flip);
    void close();
    void writeLatest();

signals:
    void finished(const QString &reason);

private:
    QProcess *m_proc = nullptr;
    QImage m_latest;
    bool m_pending = false;
    QSize m_size;
    bool m_flip = false;
};

} // namespace vas
