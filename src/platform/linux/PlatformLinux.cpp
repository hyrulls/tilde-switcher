// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/Platform.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QStringList>
#include <QTextStream>

namespace vas::platform {

static quint64 meminfo(const char *key)
{
    QFile f(QStringLiteral("/proc/meminfo"));
    if (!f.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray k(key);
    // /proc files report size 0, so atEnd() is unreliable: read everything at once.
    for (const QByteArray &line : f.readAll().split('\n')) {
        if (line.startsWith(k)) {
            const QList<QByteArray> parts = line.simplified().split(' ');
            return parts.size() >= 2 ? parts[1].toULongLong() * 1024ULL : 0;
        }
    }
    return 0;
}

quint64 totalMemoryBytes() { return meminfo("MemTotal:"); }
quint64 availableMemoryBytes() { return meminfo("MemAvailable:"); }

bool cpuTimes(quint64 &idle, quint64 &total)
{
    QFile f(QStringLiteral("/proc/stat"));
    if (!f.open(QIODevice::ReadOnly))
        return false;
    const QList<QByteArray> p = f.readLine().simplified().split(' ');
    if (p.size() < 5 || p[0] != "cpu")
        return false;
    total = 0;
    for (int i = 1; i < p.size(); ++i)
        total += p[i].toULongLong();
    idle = p[4].toULongLong() + (p.size() > 5 ? p[5].toULongLong() : 0); // idle + iowait
    return true;
}

double cpuTemperatureC()
{
    // Prefer a CPU package sensor, fall back to the first thermal zone.
    const QDir hw(QStringLiteral("/sys/class/hwmon"));
    for (const QString &d : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QFile n(hw.filePath(d + QStringLiteral("/name")));
        if (!n.open(QIODevice::ReadOnly))
            continue;
        const QByteArray name = n.readAll().trimmed();
        if (name == "coretemp" || name == "k10temp" || name == "zenpower") {
            QFile t(hw.filePath(d + QStringLiteral("/temp1_input")));
            if (t.open(QIODevice::ReadOnly))
                return t.readAll().trimmed().toDouble() / 1000.0;
        }
    }
    QFile z(QStringLiteral("/sys/class/thermal/thermal_zone0/temp"));
    if (z.open(QIODevice::ReadOnly)) {
        const double v = z.readAll().trimmed().toDouble() / 1000.0;
        if (v > 0)
            return v;
    }
    return -1;
}

QString cpuModel()
{
    QFile f(QStringLiteral("/proc/cpuinfo"));
    if (!f.open(QIODevice::ReadOnly))
        return {};
    for (const QByteArray &raw : f.readAll().split('\n')) {
        const QString line = QString::fromUtf8(raw);
        if (line.startsWith(QLatin1String("model name")))
            return line.section(QLatin1Char(':'), 1).trimmed();
    }
    return {};
}

bool runElevatedAndWait(const QString &, const QStringList &, int *)
{
    return false; // Linux uses v4l2loopback; nothing needs elevation at run time
}

} // namespace vas::platform
