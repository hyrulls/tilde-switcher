// SPDX-License-Identifier: GPL-3.0-or-later
// Compositor (white paper 4.4 modules 6, 9, 10): renders Program, Clean Feed,
// Preview and Multiview on its own thread at the Program frame rate.
//
// Rendering backend: QPainter on the CPU. This is the reference implementation
// whose output every other backend must match. An OpenGL/Vulkan backend
// (white paper 4.1) can replace renderProgram()/renderPreview() without
// changing the switcher, outputs or UI.
#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QSize>
#include <atomic>
#include <functional>

#include "switcher/SwitcherEngine.h"

class QTimer;
class QPainter;

namespace vas {

class SourceManager;
class FrameHub;

struct CompositorStats {
    double fps = 0;
    double renderMs = 0;
    quint64 dropped = 0;
};

class Compositor : public QObject
{
    Q_OBJECT
public:
    Compositor(SwitcherEngine *switcher, SourceManager *sources, FrameHub *hub);
    ~Compositor() override;

    CompositorStats stats() const;
    void setMultiviewRate(int hz) { m_mvRate = hz; }
    int multiviewRate() const { return m_mvRate; }
    QSize outputSize() const { return m_size; }

    // Pure rendering helpers (also used by unit tests).
    static void drawTransition(QPainter &p, const QImage &a, const QImage &b, const SwitcherSnapshot &s, QSize size);
    static QImage buildKeyMatte(const QImage &fill, const SwitcherSnapshot &s, QSize matteSize);
    static void drawDownstream(QPainter &p, const SwitcherSnapshot &s, QSize size, double timeSec);
    static QRectF pipRect(const SwitcherSnapshot &s, QSize size);

    // SuperSource (white paper 3.1 "PIP", extended): several sources in 16:9 boxes.
    static QList<QRectF> superSourceLayout(const QString &layout, QSize size);
    static void drawSuperSource(QPainter &p, const SwitcherSnapshot &s, QSize size,
                                const std::function<QImage(int)> &frameOf,
                                const std::function<QString(int)> &nameOf);

public slots:
    void start(QSize size, int fps);
    void stop();

private slots:
    void renderFrame();

private:
    void drawKeyers(QPainter &p, const SwitcherSnapshot &s, const QImage &matte, const QImage &pipFrame, QSize size);

    SwitcherEngine *m_switcher;
    SourceManager *m_sources;
    FrameHub *m_hub;
    QTimer *m_timer = nullptr;
    QSize m_size{1280, 720};
    QSize m_previewSize{960, 540};
    int m_fps = 30;
    std::atomic<int> m_mvRate{30};
    QElapsedTimer m_clock;
    qint64 m_lastFrame = -1;
    qint64 m_lastMv = -1;
    int m_frames = 0;
    qint64 m_fpsWindow = 0;

    std::atomic<double> m_statFps{0};
    std::atomic<double> m_statRender{0};
    std::atomic<quint64> m_statDropped{0};
};

} // namespace vas
