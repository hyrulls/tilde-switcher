// SPDX-License-Identifier: GPL-3.0-or-later
// Application: owns and wires every engine; the single object exposed to QML ("App").
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QThread>
#include <QTimer>
#include <array>

namespace vas {

class ConfigManager;
class DeviceDiscovery;
class SourceManager;
class SwitcherEngine;
class FrameHub;
class Compositor;
class AudioEngine;
class OutputManager;
class MacroEngine;
class HardwareProfiler;
class SystemMonitor;

class Application : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *config READ config CONSTANT)
    Q_PROPERTY(QObject *devices READ devices CONSTANT)
    Q_PROPERTY(QObject *sources READ sources CONSTANT)
    Q_PROPERTY(QObject *switcher READ switcher CONSTANT)
    Q_PROPERTY(QObject *audio READ audio CONSTANT)
    Q_PROPERTY(QObject *outputs READ outputs CONSTANT)
    Q_PROPERTY(QObject *macros READ macros CONSTANT)
    Q_PROPERTY(QObject *hardware READ hardware CONSTANT)
    Q_PROPERTY(QObject *monitor READ monitor CONSTANT)
    Q_PROPERTY(QString profile READ profile NOTIFY profileChanged)
    Q_PROPERTY(QString outputFormat READ outputFormat NOTIFY profileChanged)
    Q_PROPERTY(int cameraCount READ cameraCount NOTIFY profileChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(int multiviewRate READ multiviewRate WRITE setMultiviewRate NOTIFY multiviewRateChanged)
    Q_PROPERTY(bool firstRun READ firstRun WRITE setFirstRun NOTIFY firstRunChanged)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    explicit Application(const QString &forcedProfile = {}, QObject *parent = nullptr);
    ~Application() override;

    Q_INVOKABLE bool setProfile(const QString &id);
    Q_INVOKABLE void saveSettings();
    Q_INVOKABLE QString busName(int i) const;
    Q_INVOKABLE QString formatDuration(qint64 ms) const;
    Q_INVOKABLE QString formatBytes(qint64 bytes) const;
    Q_INVOKABLE QString localFile(const QUrl &url) const;
    void shutdown(); // stops outputs safely so files are finalised

    QObject *config() const;
    QObject *devices() const;
    QObject *sources() const;
    QObject *switcher() const;
    QObject *audio() const;
    QObject *outputs() const;
    QObject *macros() const;
    QObject *hardware() const;
    QObject *monitor() const;

    SwitcherEngine *switcherEngine() const { return m_switcher; }
    OutputManager *outputManager() const { return m_outputs; }
    SystemMonitor *systemMonitor() const { return m_monitor; }
    HardwareProfiler *hardwareProfiler() const { return m_hardware; }
    FrameHub *frameHub() const { return m_hub; }

    QString profile() const { return m_profile; }
    QString outputFormat() const;
    int cameraCount() const;
    QString language() const { return m_language; }
    void setLanguage(const QString &l);
    QString theme() const { return m_theme; }
    void setTheme(const QString &t);
    int multiviewRate() const;
    void setMultiviewRate(int hz);
    bool firstRun() const { return m_firstRun; }
    void setFirstRun(bool v);
    QString version() const;

signals:
    void profileChanged();
    void languageChanged();
    void themeChanged();
    void multiviewRateChanged();
    void firstRunChanged();

private:
    void applyProfile();
    void applyLanguageToEngines();
    void loadSettings();

    ConfigManager *m_config;
    DeviceDiscovery *m_devices;
    SourceManager *m_sources;
    SwitcherEngine *m_switcher;
    FrameHub *m_hub;
    Compositor *m_compositor;
    AudioEngine *m_audio;
    OutputManager *m_outputs;
    MacroEngine *m_macros;
    HardwareProfiler *m_hardware;
    SystemMonitor *m_monitor;
    QThread m_renderThread;
    QTimer m_tick;
    QTimer m_talkTimer;
    std::array<qint64, 16> m_talkUntil{};
    QElapsedTimer m_clock;
    QString m_profile = QStringLiteral("pro");
    QString m_language = QStringLiteral("ms");
    QString m_theme = QStringLiteral("dark");
    bool m_firstRun = true;
};

} // namespace vas
