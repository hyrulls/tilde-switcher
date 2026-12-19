// SPDX-License-Identifier: GPL-3.0-or-later
// Hardware detection + profile recommendation (white paper 6.1–6.2).
#pragma once

#include <QObject>
#include <QStringList>

namespace vas {

class DeviceDiscovery;

class HardwareProfiler : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString cpuModel READ cpuModel NOTIFY detected)
    Q_PROPERTY(int logicalCores READ logicalCores NOTIFY detected)
    Q_PROPERTY(double ramGiB READ ramGiB NOTIFY detected)
    Q_PROPERTY(QString gpu READ gpu NOTIFY detected)
    Q_PROPERTY(QStringList hardwareEncoders READ hardwareEncoders NOTIFY detected)
    Q_PROPERTY(int captureDevices READ captureDevices NOTIFY detected)
    Q_PROPERTY(int audioDevices READ audioDevices NOTIFY detected)
    Q_PROPERTY(double storageFreeGiB READ storageFreeGiB NOTIFY detected)
    Q_PROPERTY(QString recommendedProfile READ recommendedProfile NOTIFY detected)
    Q_PROPERTY(QString os READ os CONSTANT)

public:
    explicit HardwareProfiler(DeviceDiscovery *devices, QObject *parent = nullptr);

    Q_INVOKABLE void detect(const QString &storagePath = {});
    void setGpu(const QString &gpu);
    static QString recommend(int logicalCores, double ramGiB);

    QString cpuModel() const { return m_cpu; }
    int logicalCores() const { return m_cores; }
    double ramGiB() const { return m_ram; }
    QString gpu() const { return m_gpu; }
    QStringList hardwareEncoders() const { return m_hwEnc; }
    int captureDevices() const { return m_capture; }
    int audioDevices() const { return m_audio; }
    double storageFreeGiB() const { return m_storage; }
    QString recommendedProfile() const { return m_recommended; }
    QString os() const;

signals:
    void detected();

private:
    DeviceDiscovery *m_devices;
    QString m_cpu, m_gpu = QStringLiteral("—"), m_recommended = QStringLiteral("basic");
    int m_cores = 0, m_capture = 0, m_audio = 0;
    double m_ram = 0, m_storage = 0;
    QStringList m_hwEnc;
};

} // namespace vas
