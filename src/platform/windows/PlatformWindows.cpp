// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/Platform.h"

#include <QSettings>
#include <windows.h>

namespace vas::platform {

quint64 totalMemoryBytes()
{
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof(m);
    return GlobalMemoryStatusEx(&m) ? m.ullTotalPhys : 0;
}

quint64 availableMemoryBytes()
{
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof(m);
    return GlobalMemoryStatusEx(&m) ? m.ullAvailPhys : 0;
}

static quint64 ft(const FILETIME &f) { return (quint64(f.dwHighDateTime) << 32) | f.dwLowDateTime; }

bool cpuTimes(quint64 &idle, quint64 &total)
{
    FILETIME i, k, u;
    if (!GetSystemTimes(&i, &k, &u))
        return false;
    idle = ft(i);
    total = ft(k) + ft(u); // kernel time already includes idle time
    return true;
}

double cpuTemperatureC()
{
    return -1; // needs WMI/vendor SDK with admin rights; reported as unavailable
}

QString cpuModel()
{
    QSettings s(QStringLiteral("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0"),
                QSettings::NativeFormat);
    return s.value(QStringLiteral("ProcessorNameString")).toString().trimmed();
}

} // namespace vas::platform
