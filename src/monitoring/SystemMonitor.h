// SPDX-License-Identifier: GPL-3.0-or-later
// System Monitor (white paper 4.4 module 19, 6.3): measures real load and raises
// performance warnings. It never lowers Program quality on its own — the
// operator decides (white paper 6.3).
#pragma once

#include <QObject>
#include <QTimer>

namespace vas {

class Compositor;

class SystemMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double cpuPercent READ cpuPercent NOTIFY updated)
    Q_PROPERTY(double ramUsedGiB READ ramUsedGiB NOTIFY updated)
    Q_PROPERTY(double ramTotalGiB READ ramTotalGiB NOTIFY updated)
    Q_PROPERTY(double temperatureC READ temperatureC NOTIFY updated)
    Q_PROPERTY(double fps READ fps NOTIFY updated)
    Q_PROPERTY(int targetFps READ targetFps NOTIFY updated)
    Q_PROPERTY(double renderMs READ renderMs NOTIFY updated)
    Q_PROPERTY(quint64 droppedFrames READ droppedFrames NOTIFY updated)
    Q_PROPERTY(bool overloaded READ overloaded NOTIFY overloadChanged)

public:
    explicit SystemMonitor(QObject *parent = nullptr);
    void setCompositor(Compositor *c, int targetFps);

    double cpuPercent() const { return m_cpu; }
    double ramUsedGiB() const { return m_ramUsed; }
    double ramTotalGiB() const { return m_ramTotal; }
    double temperatureC() const { return m_temp; }
    double fps() const { return m_fps; }
    int targetFps() const { return m_target; }
    double renderMs() const { return m_render; }
    quint64 droppedFrames() const { return m_dropped; }
    bool overloaded() const { return m_overloaded; }
    Q_INVOKABLE void acknowledge(); // operator dismissed the warning

signals:
    void updated();
    void overloadChanged();

private:
    void sample();
    QTimer m_timer;
    Compositor *m_comp = nullptr;
    quint64 m_lastIdle = 0, m_lastTotal = 0;
    double m_cpu = 0, m_ramUsed = 0, m_ramTotal = 0, m_temp = -1, m_fps = 0, m_render = 0;
    quint64 m_dropped = 0;
    int m_target = 30;
    int m_hot = 0;
    int m_quietUntil = 0;
    int m_seconds = 0;
    bool m_overloaded = false;
};

} // namespace vas
