// SPDX-License-Identifier: GPL-3.0-or-later
#include "SwitcherEngine.h"
#include "core/Types.h"

#include <QMutexLocker>
#include <algorithm>

namespace vas {

namespace {
const QStringList kTypes = {"cut", "mix", "dip", "wipe", "stinger", "fade"};
const QStringList kWipes = {"h", "v", "iris", "diag"};
const QStringList kCorners = {"br", "bl", "tr", "tl"};

double approach(double v, bool on, double step) { return std::clamp(v + (on ? step : -step), 0.0, 1.0); }
} // namespace

// Small helper: assign under the snapshot mutex and emit only on change.
#define VAS_SET(member, value, sig)                                                                \
    do {                                                                                           \
        if (member == (value))                                                                     \
            return;                                                                                \
        {                                                                                          \
            QMutexLocker l(&m_mx);                                                                 \
            member = (value);                                                                      \
        }                                                                                          \
        emit sig();                                                                                \
    } while (0)

SwitcherEngine::SwitcherEngine(QObject *parent) : QObject(parent) {}

bool SwitcherEngine::isAvailable(int s) const
{
    if (s < 0 || s >= kSourceCount)
        return false;
    return s >= kCameraSlots || s < m_cameraCount;
}

void SwitcherEngine::setCameraCount(int n)
{
    n = std::clamp(n, 1, kCameraSlots);
    if (n == m_cameraCount)
        return;
    {
        QMutexLocker l(&m_mx);
        m_cameraCount = n;
        if (!isAvailable(m_program))
            m_program = kSourceMP1;
        if (!isAvailable(m_preview))
            m_preview = 0;
        m_auto = false;
        m_position = 0;
    }
    emit cameraCountChanged();
    emit programChanged();
    emit previewChanged();
    emit positionChanged();
}

void SwitcherEngine::setLabels(const QString &live, const QString &stinger)
{
    QMutexLocker l(&m_mx);
    m_liveLabel = live;
    m_stingerLabel = stinger;
}

void SwitcherEngine::setPreview(int s)
{
    if (!isAvailable(s)) {
        emit rejected(s);
        return;
    }
    VAS_SET(m_preview, s, previewChanged);
}

bool SwitcherEngine::hotCut(int s)
{
    if (!isAvailable(s)) {
        emit rejected(s);
        return false;
    }
    {
        QMutexLocker l(&m_mx);
        m_auto = false;
        m_position = 0;
        m_tbarValue = m_tbarOrigin;
        m_program = s;
    }
    emit positionChanged();
    emit programChanged();
    emit transitionCompleted(s);
    return true;
}

void SwitcherEngine::cut()
{
    {
        QMutexLocker l(&m_mx);
        m_auto = false;
        m_position = 0;
        m_tbarValue = m_tbarOrigin;
        std::swap(m_program, m_preview);
    }
    emit positionChanged();
    emit programChanged();
    emit previewChanged();
    emit transitionCompleted(m_program);
}

void SwitcherEngine::swap() { cut(); }

void SwitcherEngine::autoTransition()
{
    if (m_auto)
        return;
    if (m_type == QLatin1String("cut") || m_durationMs <= 0) {
        finishTransition();
        return;
    }
    QMutexLocker l(&m_mx);
    m_auto = true;
    m_autoStart = m_now;
}

void SwitcherEngine::setTbar(double v)
{
    if (m_auto)
        return;
    v = std::clamp(v, 0.0, 1.0);
    const double p = std::abs(v - m_tbarOrigin);
    if (m_type == QLatin1String("cut")) {
        if (p > 0.5)
            finishTransition();
        return;
    }
    if (p >= 0.999) {
        finishTransition();
        return;
    }
    setPosition(p, v);
}

void SwitcherEngine::setPosition(double p, double tbar)
{
    {
        QMutexLocker l(&m_mx);
        m_position = p;
        m_tbarValue = tbar;
    }
    emit positionChanged();
}

void SwitcherEngine::finishTransition()
{
    {
        QMutexLocker l(&m_mx);
        std::swap(m_program, m_preview);
        m_position = 0;
        m_auto = false;
        m_tbarOrigin = m_tbarOrigin > 0.5 ? 0.0 : 1.0;
        m_tbarValue = m_tbarOrigin;
    }
    emit positionChanged();
    emit programChanged();
    emit previewChanged();
    emit transitionCompleted(m_program);
}

void SwitcherEngine::toggleFtb()
{
    m_ftbOn = !m_ftbOn;
    emit ftbChanged();
}

void SwitcherEngine::tick(qint64 now)
{
    m_now = now;
    const double dt = m_lastTick < 0 ? 0.0 : std::clamp((now - m_lastTick) / 1000.0, 0.0, 0.1);
    m_lastTick = now;

    if (m_auto) {
        const double p = double(now - m_autoStart) / double(std::max(1, m_durationMs));
        if (p >= 1.0)
            finishTransition();
        else
            setPosition(p, m_tbarOrigin > 0.5 ? 1.0 - p : p);
    }

    const double step = dt / 0.5; // keyer fade: 500 ms
    const double oldFtb = m_ftb;
    {
        QMutexLocker l(&m_mx);
        m_uskA = approach(m_uskA, m_uskOn, step);
        m_pipA = approach(m_pipA, m_pipOn, step);
        m_dsk1A = approach(m_dsk1A, m_dsk1On, step);
        m_dsk2A = approach(m_dsk2A, m_dsk2On, step);
        m_dsk2P = std::clamp(m_dsk2P + (m_dsk2On ? dt / 0.7 : -dt / 0.5), 0.0, 1.0);
        m_ftb = approach(m_ftb, m_ftbOn, dt * 1000.0 / std::max(1, m_ftbRateMs));
    }
    if (oldFtb != m_ftb)
        emit ftbChanged();
}

SwitcherSnapshot SwitcherEngine::snapshot() const
{
    QMutexLocker l(&m_mx);
    SwitcherSnapshot s;
    s.program = m_program;
    s.preview = m_preview;
    s.position = m_position;
    s.type = m_type;
    s.wipe = m_wipe;
    s.dipColor = m_dip;
    s.ftb = m_ftb;
    s.uskAlpha = m_uskA;
    s.uskMode = m_uskMode;
    s.uskFill = m_uskFill;
    s.uskKeyColor = m_uskKeyColor;
    s.uskThreshold = m_uskThreshold;
    s.uskSoftness = m_uskSoftness;
    s.uskSpill = m_uskSpill;
    s.pipAlpha = m_pipA;
    s.pipSource = m_pipSource;
    s.pipCorner = m_pipCorner;
    s.pipSize = m_pipSize;
    s.dsk1Alpha = m_dsk1A;
    s.dsk2Alpha = m_dsk2A;
    s.dsk2Progress = m_dsk2P;
    s.ltName = m_ltName;
    s.ltTitle = m_ltTitle;
    s.logo = m_logo;
    s.liveLabel = m_liveLabel;
    s.stingerLabel = m_stingerLabel;
    s.ssrcLayout = m_ssrcLayout;
    s.ssrcBoxes = m_ssrcBoxes;
    s.ssrcLabels = m_ssrcLabels;
    s.ssrcHighlight = m_ssrcHighlight;
    s.talkingMask = m_talking;
    return s;
}

void SwitcherEngine::setTransitionType(const QString &t)
{
    if (!kTypes.contains(t))
        return;
    VAS_SET(m_type, t, transitionSettingsChanged);
}
void SwitcherEngine::setDurationMs(int ms) { VAS_SET(m_durationMs, std::clamp(ms, 40, 10000), transitionSettingsChanged); }
void SwitcherEngine::setWipePattern(const QString &w)
{
    if (!kWipes.contains(w))
        return;
    VAS_SET(m_wipe, w, transitionSettingsChanged);
}
void SwitcherEngine::setDipColor(const QColor &c) { VAS_SET(m_dip, c, transitionSettingsChanged); }
void SwitcherEngine::setFtbRateMs(int ms) { VAS_SET(m_ftbRateMs, std::clamp(ms, 100, 5000), ftbChanged); }

void SwitcherEngine::setUskOnAir(bool v) { VAS_SET(m_uskOn, v, keyersChanged); }
void SwitcherEngine::setUskMode(const QString &v)
{
    if (v != QLatin1String("chroma") && v != QLatin1String("luma"))
        return;
    VAS_SET(m_uskMode, v, keyersChanged);
}
void SwitcherEngine::setUskFill(int v)
{
    if (v < 0 || v >= kSourceBlack)
        return;
    VAS_SET(m_uskFill, v, keyersChanged);
}
void SwitcherEngine::setUskKeyColor(const QString &v)
{
    if (v != QLatin1String("green") && v != QLatin1String("blue"))
        return;
    VAS_SET(m_uskKeyColor, v, keyersChanged);
}
void SwitcherEngine::setUskThreshold(int v) { VAS_SET(m_uskThreshold, std::clamp(v, 0, 120), keyersChanged); }
void SwitcherEngine::setUskSoftness(int v) { VAS_SET(m_uskSoftness, std::clamp(v, 1, 120), keyersChanged); }
void SwitcherEngine::setUskSpill(bool v) { VAS_SET(m_uskSpill, v, keyersChanged); }
void SwitcherEngine::setPipOnAir(bool v) { VAS_SET(m_pipOn, v, keyersChanged); }
void SwitcherEngine::setPipSource(int v)
{
    if (v < 0 || v >= kSourceBlack)
        return;
    VAS_SET(m_pipSource, v, keyersChanged);
}
void SwitcherEngine::setPipCorner(const QString &v)
{
    if (!kCorners.contains(v))
        return;
    VAS_SET(m_pipCorner, v, keyersChanged);
}
void SwitcherEngine::setPipSize(int v) { VAS_SET(m_pipSize, std::clamp(v, 15, 50), keyersChanged); }
void SwitcherEngine::setDsk1OnAir(bool v) { VAS_SET(m_dsk1On, v, keyersChanged); }
void SwitcherEngine::setDsk2OnAir(bool v)
{
    if (v && !m_dsk2On) {
        QMutexLocker l(&m_mx);
        m_dsk2P = 0; // replay the slide-in
    }
    VAS_SET(m_dsk2On, v, keyersChanged);
}
void SwitcherEngine::setLowerThirdName(const QString &v) { VAS_SET(m_ltName, v, keyersChanged); }
void SwitcherEngine::setLowerThirdTitle(const QString &v) { VAS_SET(m_ltTitle, v, keyersChanged); }

bool SwitcherEngine::loadLogo(const QString &file)
{
    QImage img(file);
    if (img.isNull())
        return false;
    img = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    {
        QMutexLocker l(&m_mx);
        m_logo = img;
    }
    emit keyersChanged();
    return true;
}

void SwitcherEngine::resetLogo()
{
    {
        QMutexLocker l(&m_mx);
        m_logo = QImage();
    }
    emit keyersChanged();
}

// ---- SuperSource ------------------------------------------------------------

int SwitcherEngine::boxCountForLayout(const QString &l)
{
    if (l == QLatin1String("2up"))
        return 2;
    if (l == QLatin1String("2x2"))
        return 4;
    if (l == QLatin1String("3x2") || l == QLatin1String("1+5"))
        return 6;
    return 0;
}

void SwitcherEngine::setSsrcLayout(const QString &v)
{
    if (boxCountForLayout(v) == 0)
        return;
    VAS_SET(m_ssrcLayout, v, superSourceChanged);
}

QVariantList SwitcherEngine::ssrcBoxes() const
{
    QVariantList l;
    for (int b : m_ssrcBoxes)
        l.append(b);
    return l;
}

void SwitcherEngine::setSsrcBox(int box, int source)
{
    // Boxes take cameras, MP1 or BARS; BLK and SSRC itself are not allowed (no recursion).
    if (box < 0 || box >= kSuperSourceBoxes || source < -1 || source >= kSourceBlack)
        return;
    if (m_ssrcBoxes[box] == source)
        return;
    {
        QMutexLocker l(&m_mx);
        m_ssrcBoxes[box] = source;
    }
    emit superSourceChanged();
}

void SwitcherEngine::setSsrcBoxes(const QVariantList &boxes)
{
    for (int i = 0; i < std::min<int>(boxes.size(), kSuperSourceBoxes); ++i)
        setSsrcBox(i, boxes[i].toInt());
}

void SwitcherEngine::setSsrcLabels(bool v) { VAS_SET(m_ssrcLabels, v, superSourceChanged); }
void SwitcherEngine::setSsrcHighlight(bool v) { VAS_SET(m_ssrcHighlight, v, superSourceChanged); }
void SwitcherEngine::setTalkingMask(int mask) { VAS_SET(m_talking, mask, talkingChanged); }

} // namespace vas
