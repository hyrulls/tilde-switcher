// SPDX-License-Identifier: GPL-3.0-or-later
// Device Discovery (white paper 4.4 module 1): finds cameras, capture cards and
// audio interfaces through GstDeviceMonitor (V4L2 / PipeWire / ALSA on Linux,
// Media Foundation / WASAPI on Windows).
#pragma once

#include <QHash>
#include <QObject>
#include <QVariantList>

typedef struct _GstDevice GstDevice;
typedef struct _GstDeviceMonitor GstDeviceMonitor;
typedef struct _GstElement GstElement;

namespace vas {

class DeviceDiscovery : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList videoDevices READ videoDevices NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList audioDevices READ audioDevices NOTIFY devicesChanged)

public:
    explicit DeviceDiscovery(QObject *parent = nullptr);
    ~DeviceDiscovery() override;

    Q_INVOKABLE void refresh();
    QVariantList videoDevices() const { return m_video; }
    QVariantList audioDevices() const { return m_audio; }

    // Creates a new source element for the device id (caller owns the floating ref).
    GstElement *createElement(const QString &id) const;
    QString displayName(const QString &id) const;
    int videoCount() const { return m_video.size(); }

signals:
    void devicesChanged();

private:
    void clear();
    GstDeviceMonitor *m_monitor = nullptr;
    QHash<QString, GstDevice *> m_devices;
    QVariantList m_video;
    QVariantList m_audio;
};

} // namespace vas
