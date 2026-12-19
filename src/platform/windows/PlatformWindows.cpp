// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/Platform.h"

#include <QSettings>
#include <windows.h>
#include <shellapi.h>
#include <QDir>
#include <string>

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

bool runElevatedAndWait(const QString &program, const QStringList &args, int *exitCode)
{
    QString params;
    for (const QString &a : args) {
        QString q = a;
        q.replace(QLatin1Char('"'), QStringLiteral("\\\""));
        params += (params.isEmpty() ? QString() : QStringLiteral(" "))
                + (q.contains(QLatin1Char(' ')) || q.isEmpty() ? QLatin1Char('"') + q + QLatin1Char('"') : q);
    }
    const std::wstring file = QDir::toNativeSeparators(program).toStdWString();
    const std::wstring par = params.toStdWString();
    SHELLEXECUTEINFOW ei{};
    ei.cbSize = sizeof(ei);
    ei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    ei.lpVerb = L"runas"; // triggers the UAC prompt
    ei.lpFile = file.c_str();
    ei.lpParameters = par.c_str();
    ei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&ei) || !ei.hProcess)
        return false; // user declined or the file could not run
    WaitForSingleObject(ei.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(ei.hProcess, &code);
    CloseHandle(ei.hProcess);
    if (exitCode)
        *exitCode = int(code);
    return true;
}

} // namespace vas::platform
