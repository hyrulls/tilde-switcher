// SPDX-License-Identifier: GPL-3.0-or-later
// Thin OS layer for hardware detection and system monitoring (white paper 6.1).
#pragma once

#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace vas::platform {

quint64 totalMemoryBytes();
quint64 availableMemoryBytes();
bool cpuTimes(quint64 &idle, quint64 &total); // cumulative, for load calculation
double cpuTemperatureC();                     // < 0 when no sensor is readable
QString cpuModel();
// Runs `program` with administrator rights (UAC) and waits for it. Windows only;
// returns false elsewhere or when the user declines.
bool runElevatedAndWait(const QString &program, const QStringList &args, int *exitCode);

} // namespace vas::platform
