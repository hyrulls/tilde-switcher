// SPDX-License-Identifier: GPL-3.0-or-later
#include "SystemMonitor.h"
#include "compositor/Compositor.h"
#include "platform/Platform.h"

namespace vas {

SystemMonitor::SystemMonitor(QObject *parent) : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &SystemMonitor::sample);
    m_timer.start(1000);
    sample();
}

void SystemMonitor::setCompositor(Compositor *c, int targetFps)
{
    m_comp = c;
    m_target = targetFps;
}

void SystemMonitor::acknowledge()
{
    m_quietUntil = m_seconds + 30;
    m_hot = 0;
    if (m_overloaded) {
        m_overloaded = false;
        emit overloadChanged();
    }
}

void SystemMonitor::sample()
{
    ++m_seconds;
    quint64 idle = 0, total = 0;
    if (platform::cpuTimes(idle, total)) {
        if (m_lastTotal && total > m_lastTotal)
            m_cpu = 100.0 * (1.0 - double(idle - m_lastIdle) / double(total - m_lastTotal));
        m_lastIdle = idle;
        m_lastTotal = total;
    }
    m_ramTotal = platform::totalMemoryBytes() / 1073741824.0;
    m_ramUsed = m_ramTotal - platform::availableMemoryBytes() / 1073741824.0;
    m_temp = platform::cpuTemperatureC();
    if (m_comp) {
        const CompositorStats s = m_comp->stats();
        m_fps = s.fps;
        m_render = s.renderMs;
        m_dropped = s.dropped;
    }
    const bool hot = m_cpu > 85.0 || (m_fps > 0 && m_fps < m_target * 0.85);
    m_hot = hot ? m_hot + 1 : 0;
    const bool over = m_hot >= 3 && m_seconds >= m_quietUntil;
    if (over != m_overloaded) {
        m_overloaded = over;
        emit overloadChanged();
    }
    emit updated();
}

} // namespace vas
