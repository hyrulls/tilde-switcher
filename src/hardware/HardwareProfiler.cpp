// SPDX-License-Identifier: GPL-3.0-or-later
#include "HardwareProfiler.h"
#include "capture/DeviceDiscovery.h"
#include "platform/Platform.h"
#include "recording/OutputSession.h"

#include <QDir>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>

namespace vas {

HardwareProfiler::HardwareProfiler(DeviceDiscovery *devices, QObject *parent) : QObject(parent), m_devices(devices) {}

QString HardwareProfiler::os() const { return QSysInfo::prettyProductName(); }

QString HardwareProfiler::recommend(int cores, double ram)
{
    // Targets from white paper 6.2 (planning targets, not guarantees).
    if (ram >= 56 && cores >= 12)
        return QStringLiteral("pro");
    if (ram >= 28 && cores >= 8)
        return QStringLiteral("standard");
    return QStringLiteral("basic");
}

void HardwareProfiler::detect(const QString &storagePath)
{
    m_cpu = platform::cpuModel();
    m_cores = QThread::idealThreadCount();
    m_ram = platform::totalMemoryBytes() / 1073741824.0;
    m_hwEnc = EncoderSelector::availableHardware();
    m_capture = m_devices ? m_devices->videoDevices().size() : 0;
    m_audio = m_devices ? m_devices->audioDevices().size() : 0;
    const QStorageInfo st(storagePath.isEmpty() || !QDir(storagePath).exists() ? QDir::homePath() : storagePath);
    m_storage = st.bytesAvailable() / 1073741824.0;
    m_recommended = recommend(m_cores, m_ram);
    emit detected();
}

void HardwareProfiler::setGpu(const QString &gpu)
{
    m_gpu = gpu.isEmpty() ? QStringLiteral("—") : gpu;
    emit detected();
}

} // namespace vas
