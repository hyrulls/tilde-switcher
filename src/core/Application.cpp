// SPDX-License-Identifier: GPL-3.0-or-later
#include "Application.h"
#include <QDir>

#include "ConfigManager.h"
#include "Types.h"
#include "audio/AudioEngine.h"
#include "capture/DeviceDiscovery.h"
#include "capture/SourceManager.h"
#include "compositor/Compositor.h"
#include "hardware/HardwareProfiler.h"
#include "macro/MacroEngine.h"
#include "monitoring/SystemMonitor.h"
#include "recording/OutputManager.h"
#include "switcher/SwitcherEngine.h"
#include "video/FrameHub.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUrl>

#ifndef VAS_VERSION
#define VAS_VERSION "1.3.1"
#endif

namespace vas {

Application::Application(const QString &forcedProfile, QObject *parent) : QObject(parent)
{
    m_config = new ConfigManager({}, this);
    m_devices = new DeviceDiscovery(this);
    m_sources = new SourceManager(m_devices, this);
    m_switcher = new SwitcherEngine(this);
    m_hub = new FrameHub(this);
    m_audio = new AudioEngine(m_devices, this);
    m_outputs = new OutputManager(m_hub, m_audio, this);
    m_macros = new MacroEngine(m_switcher, m_audio, this);
    m_hardware = new HardwareProfiler(m_devices, this);
    m_monitor = new SystemMonitor(this);

#ifdef VAS_ALLOW_GPL_ENCODERS
    m_outputs->setAllowGplEncoders(true);
#endif

    // The compositor renders on its own thread so the UI never stalls the video.
    m_compositor = new Compositor(m_switcher, m_sources, m_hub);
    m_compositor->moveToThread(&m_renderThread);
    connect(&m_renderThread, &QThread::finished, m_compositor, &QObject::deleteLater);
    m_renderThread.setObjectName(QStringLiteral("vas-compositor"));
    m_renderThread.start(QThread::HighPriority);

    // Audio-follow-video tracks the switcher, including mid-transition crossfades.
    auto afv = [this] { m_audio->updateAfv(m_switcher->program(), m_switcher->preview(), m_switcher->position()); };
    connect(m_switcher, &SwitcherEngine::programChanged, this, afv);
    connect(m_switcher, &SwitcherEngine::previewChanged, this, afv);
    connect(m_switcher, &SwitcherEngine::positionChanged, this, afv);

    m_clock.start();
    m_tick.setTimerType(Qt::PreciseTimer);
    connect(&m_tick, &QTimer::timeout, this, [this] { m_switcher->tick(m_clock.elapsed()); });
    m_tick.start(8);

    // SuperSource "who is speaking": linked audio channels above −32 dBFS, held 700 ms so
    // the highlight does not flicker between syllables.
    connect(&m_talkTimer, &QTimer::timeout, this, [this] {
        const qint64 now = m_clock.elapsed();
        const int raw = m_audio->talkingMask();
        int mask = 0;
        for (int i = 0; i < kCameraSlots; ++i) {
            if (raw & (1 << i))
                m_talkUntil[i] = now + 700;
            if (m_talkUntil[i] > now)
                mask |= 1 << i;
        }
        m_switcher->setTalkingMask(mask);
    });
    m_talkTimer.start(100);

    loadSettings();
    if (!forcedProfile.isEmpty())
        m_profile = profileById(forcedProfile).id;
    m_macros->loadDefaults(QFileInfo(m_config->databasePath()).absolutePath() + QStringLiteral("/macros.json"));
    m_hardware->detect(m_outputs->recordingFolder());
    applyLanguageToEngines();
    applyProfile();
    m_audio->start();
    afv();
}

Application::~Application()
{
    shutdown();
    QMetaObject::invokeMethod(m_compositor, "stop", Qt::BlockingQueuedConnection);
    m_renderThread.quit();
    m_renderThread.wait();
    m_audio->stop();
}

QObject *Application::config() const { return m_config; }
QObject *Application::devices() const { return m_devices; }
QObject *Application::sources() const { return m_sources; }
QObject *Application::switcher() const { return m_switcher; }
QObject *Application::audio() const { return m_audio; }
QObject *Application::outputs() const { return m_outputs; }
QObject *Application::macros() const { return m_macros; }
QObject *Application::hardware() const { return m_hardware; }
QObject *Application::monitor() const { return m_monitor; }

QString Application::version() const { return QStringLiteral(VAS_VERSION); }
QString Application::busName(int i) const { return vas::busName(i); }

QString Application::formatDuration(qint64 ms) const
{
    const qint64 s = ms / 1000;
    return QStringLiteral("%1:%2:%3")
        .arg(s / 3600, 2, 10, QLatin1Char('0'))
        .arg((s / 60) % 60, 2, 10, QLatin1Char('0'))
        .arg(s % 60, 2, 10, QLatin1Char('0'));
}

QString Application::formatBytes(qint64 b) const
{
    if (b >= 1000LL * 1000 * 1000)
        return QStringLiteral("%1 GB").arg(b / 1e9, 0, 'f', 2);
    return QStringLiteral("%1 MB").arg(b / 1e6, 0, 'f', 1);
}

QString Application::localFile(const QUrl &url) const { return url.isLocalFile() ? url.toLocalFile() : url.toString(); }

QString Application::outputFormat() const
{
    const OperatingProfile p = profileById(m_profile);
    return QStringLiteral("%1×%2 · %3p").arg(p.size.width()).arg(p.size.height()).arg(p.fps);
}

int Application::cameraCount() const { return profileById(m_profile).cameras; }

bool Application::setProfile(const QString &id)
{
    const QString p = profileById(id).id;
    if (p == m_profile)
        return true;
    // Changing format mid-recording would corrupt the file: the operator must stop first.
    if (m_outputs->recording() || m_outputs->streamState() != QLatin1String("idle"))
        return false;
    m_profile = p;
    applyProfile();
    saveSettings();
    return true;
}

void Application::applyProfile()
{
    const OperatingProfile p = profileById(m_profile);
    QMetaObject::invokeMethod(m_compositor, "stop", Qt::BlockingQueuedConnection);
    m_sources->configure(p.size, p.fps, p.cameras);
    m_switcher->setCameraCount(p.cameras);
    m_outputs->configure(p.size, p.fps);
    m_monitor->setCompositor(m_compositor, p.fps);
    QMetaObject::invokeMethod(m_compositor, "start", Qt::QueuedConnection, Q_ARG(QSize, p.size), Q_ARG(int, p.fps));
    emit profileChanged();
}

int Application::multiviewRate() const { return m_compositor->multiviewRate(); }

void Application::setMultiviewRate(int hz)
{
    hz = std::clamp(hz, 5, 60);
    if (hz == m_compositor->multiviewRate())
        return;
    m_compositor->setMultiviewRate(hz);
    emit multiviewRateChanged();
}

void Application::setLanguage(const QString &l)
{
    const QString v = l == QLatin1String("en") ? QStringLiteral("en") : QStringLiteral("ms");
    if (v == m_language)
        return;
    m_language = v;
    applyLanguageToEngines();
    emit languageChanged();
}

void Application::applyLanguageToEngines()
{
    const bool en = m_language == QLatin1String("en");
    m_switcher->setLabels(en ? QStringLiteral("LIVE") : QStringLiteral("LANGSUNG"), QStringLiteral("TILDE SWITCHER"));
    m_sources->setGeneratorLabels(QStringLiteral("TILDE SWITCHER"),
                                  en ? QStringLiteral("Broadcast starting shortly")
                                     : QStringLiteral("Siaran akan bermula sebentar lagi"),
                                  en ? QStringLiteral("NO SIGNAL") : QStringLiteral("TIADA SIGNAL"));
}

void Application::setTheme(const QString &t)
{
    const QString v = t == QLatin1String("light") ? QStringLiteral("light") : QStringLiteral("dark");
    if (v == m_theme)
        return;
    m_theme = v;
    emit themeChanged();
}

void Application::setFirstRun(bool v)
{
    if (v == m_firstRun)
        return;
    m_firstRun = v;
    m_config->setValue(QStringLiteral("app/firstRun"), v);
    emit firstRunChanged();
}

void Application::loadSettings()
{
    auto c = m_config;
    m_profile = profileById(c->value("app/profile", QStringLiteral("pro")).toString()).id;
    m_language = c->value("app/language", QStringLiteral("ms")).toString() == QLatin1String("en") ? "en" : "ms";
    m_theme = c->value("app/theme", QStringLiteral("dark")).toString() == QLatin1String("light") ? "light" : "dark";
    m_firstRun = c->value("app/firstRun", true).toBool();
    m_compositor->setMultiviewRate(c->value("app/multiviewRate", 30).toInt());

    m_switcher->setTransitionType(c->value("switcher/type", QStringLiteral("mix")).toString());
    m_switcher->setDurationMs(c->value("switcher/durationMs", 1000).toInt());
    m_switcher->setWipePattern(c->value("switcher/wipe", QStringLiteral("h")).toString());
    m_switcher->setDipColor(QColor(c->value("switcher/dip", QStringLiteral("#ff3b30")).toString()));
    m_switcher->setLowerThirdName(c->value("graphics/ltName", m_switcher->lowerThirdName()).toString());
    m_switcher->setLowerThirdTitle(c->value("graphics/ltTitle", m_switcher->lowerThirdTitle()).toString());
    m_switcher->setSsrcLayout(c->value("ssrc/layout", QStringLiteral("2x2")).toString());
    m_switcher->setSsrcBoxes(c->value("ssrc/boxes", m_switcher->ssrcBoxes()).toList());
    m_switcher->setSsrcLabels(c->value("ssrc/labels", true).toBool());
    m_switcher->setSsrcHighlight(c->value("ssrc/highlight", true).toBool());

    const QVariantList slotList = c->value("sources/slotList").toList();
    for (int i = 0; i < std::min<int>(slotList.size(), kCameraSlots); ++i) {
        const QVariantMap m = slotList[i].toMap();
        m_sources->setName(i, m.value("name").toString());
        const QString kind = m.value("kind").toString();
        if (!kind.isEmpty() && kind != QLatin1String("test"))
            m_sources->setSource(i, kind, m.value("param").toString());
    }
    m_audio->restoreState(c->value("audio/channels").toList());

    {
        // Settings migrated from Virtual ATEM Studio (1.2 and earlier) carry its default
        // folder; move to the Tilde Switcher default unless the user picked another folder.
        QString folder = c->value("output/folder", m_outputs->recordingFolder()).toString();
        if (QDir::cleanPath(folder).endsWith(QLatin1String("/VirtualATEMStudio")))
            folder = m_outputs->recordingFolder();
        m_outputs->setRecordingFolder(folder);
    }
    m_outputs->setContainer(c->value("output/container", QStringLiteral("mkv")).toString());
    m_outputs->setVideoBitrateKbps(c->value("output/recKbps", 20000).toInt());
    m_outputs->setStreamProtocol(c->value("output/protocol", QStringLiteral("rtmp")).toString());
    m_outputs->setStreamUrl(c->value("output/url", m_outputs->streamUrl()).toString());
    m_outputs->setStreamBitrateKbps(c->value("output/streamKbps", 6000).toInt());
}

void Application::saveSettings()
{
    auto c = m_config;
    c->setValue("app/profile", m_profile);
    c->setValue("app/language", m_language);
    c->setValue("app/theme", m_theme);
    c->setValue("app/multiviewRate", m_compositor->multiviewRate());
    c->setValue("switcher/type", m_switcher->transitionType());
    c->setValue("switcher/durationMs", m_switcher->durationMs());
    c->setValue("switcher/wipe", m_switcher->wipePattern());
    c->setValue("switcher/dip", m_switcher->dipColor().name());
    c->setValue("graphics/ltName", m_switcher->lowerThirdName());
    c->setValue("graphics/ltTitle", m_switcher->lowerThirdTitle());
    c->setValue("ssrc/layout", m_switcher->ssrcLayout());
    c->setValue("ssrc/boxes", m_switcher->ssrcBoxes());
    c->setValue("ssrc/labels", m_switcher->ssrcLabels());
    c->setValue("ssrc/highlight", m_switcher->ssrcHighlight());
    QVariantList slotList;
    for (int i = 0; i < kCameraSlots; ++i)
        slotList.append(QVariantMap{{"name", m_sources->name(i)}, {"kind", m_sources->kind(i)}, {"param", m_sources->param(i)}});
    c->setValue("sources/slotList", slotList);
    c->setValue("audio/channels", m_audio->saveState());
    c->setValue("output/folder", m_outputs->recordingFolder());
    c->setValue("output/container", m_outputs->container());
    c->setValue("output/recKbps", m_outputs->videoBitrateKbps());
    c->setValue("output/protocol", m_outputs->streamProtocol());
    c->setValue("output/url", m_outputs->streamUrl()); // the stream key is never stored
    c->setValue("output/streamKbps", m_outputs->streamBitrateKbps());
}

void Application::shutdown()
{
    if (!m_outputs)
        return;
    const bool active = m_outputs->recording() || m_outputs->recordingStopping() ||
                        m_outputs->streamState() != QLatin1String("idle");
    m_outputs->stopAll();
    if (active) {
        // Let EOS travel through the encoders so the recording is playable.
        QEventLoop loop;
        QTimer guard;
        guard.setSingleShot(true);
        connect(&guard, &QTimer::timeout, &loop, &QEventLoop::quit);
        QTimer check;
        connect(&check, &QTimer::timeout, &loop, [&] {
            if (!m_outputs->recording() && !m_outputs->recordingStopping() &&
                m_outputs->streamState() != QLatin1String("connecting") && m_outputs->streamState() != QLatin1String("live"))
                loop.quit();
        });
        guard.start(7000);
        check.start(50);
        loop.exec();
    }
    saveSettings();
}

} // namespace vas
