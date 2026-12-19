// SPDX-License-Identifier: GPL-3.0-or-later
// Virtual ATEM Studio — common types and helpers.
#pragma once

#include <QSize>
#include <QString>
#include <cmath>

namespace vas {

// Source index map (matches the switcher bus):
// 0..5 = CAM1..CAM6, 6 = MP1 (media player), 7 = BARS, 8 = BLK (black),
// 9 = SSRC (SuperSource: several sources in boxes over a background)
constexpr int kCameraSlots = 6;
constexpr int kSourceMP1 = 6;
constexpr int kSourceBars = 7;
constexpr int kSourceBlack = 8;
constexpr int kSourceSuperSource = 9;
constexpr int kSourceCount = 10;
constexpr int kSuperSourceBoxes = 6;

inline QString busName(int i)
{
    static const char *n[] = {"CAM1", "CAM2", "CAM3", "CAM4", "CAM5", "CAM6", "MP1", "BARS", "BLK", "SSRC"};
    return (i >= 0 && i < kSourceCount) ? QString::fromLatin1(n[i]) : QString();
}

// Hardware-Adaptive Architecture — section 6.2 of the white paper.
struct OperatingProfile {
    QString id;      // basic | standard | pro
    int cameras = 6; // usable camera inputs
    QSize size;      // Program output size
    int fps = 30;    // Program frame rate
};

inline OperatingProfile profileById(const QString &id)
{
    if (id == QLatin1String("basic"))
        return {QStringLiteral("basic"), 2, {1280, 720}, 30};
    if (id == QLatin1String("standard"))
        return {QStringLiteral("standard"), 4, {1920, 1080}, 30};
    return {QStringLiteral("pro"), 6, {1920, 1080}, 60};
}

inline double dbToLin(double db) { return db <= -90.0 ? 0.0 : std::pow(10.0, db / 20.0); }
inline double linToDb(double l) { return l <= 1e-9 ? -90.0 : 20.0 * std::log10(l); }

} // namespace vas
