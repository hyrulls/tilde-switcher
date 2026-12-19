// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeviceDiscovery.h"

#include <QVariantMap>
#include <gst/gst.h>

namespace vas {

DeviceDiscovery::DeviceDiscovery(QObject *parent) : QObject(parent)
{
    m_monitor = gst_device_monitor_new();
    gst_device_monitor_add_filter(m_monitor, "Video/Source", nullptr);
    gst_device_monitor_add_filter(m_monitor, "Audio/Source", nullptr);
    refresh();
}

DeviceDiscovery::~DeviceDiscovery()
{
    clear();
    if (m_monitor)
        gst_object_unref(m_monitor);
}

void DeviceDiscovery::clear()
{
    for (GstDevice *d : std::as_const(m_devices))
        gst_object_unref(d);
    m_devices.clear();
    m_video.clear();
    m_audio.clear();
}

static QString deviceId(GstDevice *dev, int n)
{
    // Prefer a stable path so a camera keeps its slot across restarts.
    QString id;
    if (GstStructure *p = gst_device_get_properties(dev)) {
        for (const char *key : {"api.v4l2.path", "device.path", "object.path", "device.id", "device.strid"}) {
            if (const gchar *v = gst_structure_get_string(p, key)) {
                id = QString::fromUtf8(v);
                break;
            }
        }
        gst_structure_free(p);
    }
    if (id.isEmpty()) {
        gchar *name = gst_device_get_display_name(dev);
        id = QStringLiteral("%1#%2").arg(QString::fromUtf8(name)).arg(n);
        g_free(name);
    }
    return id;
}

void DeviceDiscovery::refresh()
{
    clear();
    // Probe synchronously: starting the monitor is enough to enumerate providers.
    gst_device_monitor_start(m_monitor);
    GList *list = gst_device_monitor_get_devices(m_monitor);
    int n = 0;
    for (GList *l = list; l; l = l->next, ++n) {
        auto *dev = GST_DEVICE(l->data);
        const QString id = deviceId(dev, n);
        if (m_devices.contains(id)) {
            gst_object_unref(dev);
            continue;
        }
        gchar *name = gst_device_get_display_name(dev);
        gchar *cls = gst_device_get_device_class(dev);
        QVariantMap m{{"id", id}, {"name", QString::fromUtf8(name)}, {"klass", QString::fromUtf8(cls)}};
        (g_str_has_prefix(cls, "Video") ? m_video : m_audio).append(m);
        m_devices.insert(id, dev); // keeps the reference returned by get_devices
        g_free(name);
        g_free(cls);
    }
    g_list_free(list);
    gst_device_monitor_stop(m_monitor);
    emit devicesChanged();
}

GstElement *DeviceDiscovery::createElement(const QString &id) const
{
    GstDevice *d = m_devices.value(id, nullptr);
    return d ? gst_device_create_element(d, nullptr) : nullptr;
}

QString DeviceDiscovery::displayName(const QString &id) const
{
    GstDevice *d = m_devices.value(id, nullptr);
    if (!d)
        return id;
    gchar *name = gst_device_get_display_name(d);
    QString s = QString::fromUtf8(name);
    g_free(name);
    return s;
}

} // namespace vas
