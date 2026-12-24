// SPDX-License-Identifier: GPL-3.0-or-later
// Tilde Switcher — entry point.
#include "core/Application.h"
#include "hardware/HardwareProfiler.h"
#include "monitoring/SystemMonitor.h"
#include "recording/OutputManager.h"
#include "switcher/SwitcherEngine.h"
#include "video/VideoView.h"

#include <QCommandLineParser>
#include <QDir>
#include <QFontDatabase>
#include <QFileInfo>
#include <QGuiApplication>
#if defined(__GLIBC__)
#include <malloc.h>
#endif
#include <QFile>
#include <QStandardPaths>
#include <QDirIterator>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <cstdio>
#include <gst/gst.h>

static QString detectGpu()
{
    QOpenGLContext ctx;
    if (!ctx.create())
        return {};
    QOffscreenSurface surface;
    surface.setFormat(ctx.format());
    surface.create();
    if (!ctx.makeCurrent(&surface))
        return {};
    const auto *r = reinterpret_cast<const char *>(ctx.functions()->glGetString(GL_RENDERER));
    const QString gpu = r ? QString::fromUtf8(r) : QString();
    ctx.doneCurrent();
    return gpu;
}

// Relocatable GStreamer: when plugins are shipped next to the executable (Windows
// installer, portable layouts), point GStreamer at them before gst_init().
static void useBundledGStreamer(const char *argv0)
{
    const QString dir = QFileInfo(QString::fromLocal8Bit(argv0)).absolutePath();
    const QString plugins = dir + QStringLiteral("/lib/gstreamer-1.0");
    if (!QFileInfo::exists(plugins))
        return;
    qputenv("GST_PLUGIN_PATH_1_0", QDir::toNativeSeparators(plugins).toLocal8Bit());
    qputenv("GST_PLUGIN_SYSTEM_PATH_1_0", QDir::toNativeSeparators(plugins).toLocal8Bit());
#ifdef Q_OS_WIN
    const QString scanner = dir + QStringLiteral("/libexec/gstreamer-1.0/gst-plugin-scanner.exe");
#else
    const QString scanner = dir + QStringLiteral("/libexec/gstreamer-1.0/gst-plugin-scanner");
#endif
    if (QFileInfo::exists(scanner))
        qputenv("GST_PLUGIN_SCANNER_1_0", QDir::toNativeSeparators(scanner).toLocal8Bit());
}

// 1.3.0 renamed the product from "Virtual ATEM Studio" to "Tilde Switcher". The first time
// Tilde Switcher starts, copy the old settings folder so sessions, inputs and macros carry over.
// The old folder is left untouched.
static void migrateLegacyData()
{
    const QString now = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString old = QFileInfo(now).absolutePath() + QStringLiteral("/VirtualATEMStudio");
    if (QFileInfo::exists(now + QStringLiteral("/config.sqlite")) || !QFileInfo::exists(old + QStringLiteral("/config.sqlite")))
        return;
    QDirIterator it(old, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    int copied = 0;
    while (it.hasNext()) {
        const QString src = it.next();
        const QString rel = QDir(old).relativeFilePath(src);
        if (rel.startsWith(QLatin1String("vcam-idle")) || rel == QLatin1String("akvcam.ini"))
            continue; // the virtual camera files are recreated with the new name
        const QString dst = now + QLatin1Char('/') + rel;
        QDir().mkpath(QFileInfo(dst).absolutePath());
        if (QFile::copy(src, dst))
            ++copied;
    }
    qInfo() << "[migrate] copied" << copied << "files from" << old << "to" << now;
}

int main(int argc, char *argv[])
{
#if defined(__GLIBC__)
    // Video frames (8 MB each at 1080p) are allocated on one thread and freed on another.
    // With glibc's default per-thread arenas the freed memory is cached per arena and the
    // process grows to ~800 MB over 20 minutes; two arenas keep it flat (~480 MB) and the
    // frame rate higher (measured: 22 fps vs 16 fps average on 2 cores). Must run before
    // any thread starts.
    mallopt(M_ARENA_MAX, 2);
#endif
    useBundledGStreamer(argv[0]);
    gst_init(&argc, &argv);

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("TildeSwitcher"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Tilde Switcher"));
    QGuiApplication::setApplicationVersion(QStringLiteral(VAS_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("tilde-switcher"));
    migrateLegacyData();
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/tilde-switcher.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    // Bundled Barlow (SIL OFL 1.1) gives the console the same look on every OS.
    for (const char *f : {"barlow-latin-400-normal", "barlow-latin-500-normal", "barlow-latin-600-normal",
                          "barlow-latin-700-normal", "barlow-condensed-latin-600-normal", "barlow-condensed-latin-700-normal"})
        QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/%1.woff").arg(QLatin1String(f)));
    QFont uiFont(QStringLiteral("Barlow"));
    uiFont.setPixelSize(15);
    QGuiApplication::setFont(uiFont);

    QCommandLineParser cli;
    cli.setApplicationDescription(QStringLiteral("Tilde Switcher — software live production switcher"));
    cli.addHelpOption();
    cli.addVersionOption();
    QCommandLineOption profileOpt(QStringLiteral("profile"), QStringLiteral("Operating profile: basic|standard|pro"), QStringLiteral("id"));
    QCommandLineOption langOpt(QStringLiteral("lang"), QStringLiteral("Interface language: ms|en"), QStringLiteral("code"));
    QCommandLineOption themeOpt(QStringLiteral("theme"), QStringLiteral("Theme: dark|light"), QStringLiteral("name"));
    QCommandLineOption selftestOpt(QStringLiteral("selftest"), QStringLiteral("Run for N seconds, report and exit"), QStringLiteral("seconds"));
    QCommandLineOption shotOpt(QStringLiteral("screenshot"), QStringLiteral("Save a window screenshot (with --selftest)"), QStringLiteral("file"));
    QCommandLineOption ssrcOpt(QStringLiteral("selftest-ssrc"), QStringLiteral("Put SuperSource on Program during the self-test (layout: 2up|2x2|3x2|1+5)"), QStringLiteral("layout"));
    QCommandLineOption vcamOpt(QStringLiteral("selftest-vcam"), QStringLiteral("Enable the virtual camera during the self-test"));
    QCommandLineOption sizeOpt(QStringLiteral("window-size"), QStringLiteral("Initial window size WxH"), QStringLiteral("WxH"));
    QCommandLineOption recOpt(QStringLiteral("selftest-record"), QStringLiteral("Record Program during the self-test"));
    cli.addOptions({profileOpt, langOpt, themeOpt, selftestOpt, shotOpt, recOpt, sizeOpt, ssrcOpt, vcamOpt});
    cli.process(app);

    vas::Application vasApp(cli.value(profileOpt));
    if (cli.isSet(langOpt))
        vasApp.setLanguage(cli.value(langOpt));
    if (cli.isSet(themeOpt))
        vasApp.setTheme(cli.value(themeOpt));
    const bool selftest = cli.isSet(selftestOpt);
    if (selftest)
        vasApp.setFirstRun(false);
    vasApp.hardwareProfiler()->setGpu(detectGpu());

    vas::VideoView::setHub(vasApp.frameHub());
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &vasApp);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(2); },
                     Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/TildeSwitcher/ui/qml/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 2;
    if (cli.isSet(sizeOpt)) {
        const QStringList wh = cli.value(sizeOpt).split(QLatin1Char('x'));
        if (auto *w = qobject_cast<QWindow *>(engine.rootObjects().value(0)); w && wh.size() == 2)
            w->resize(wh[0].toInt(), wh[1].toInt());
    }

    QObject::connect(&app, &QGuiApplication::aboutToQuit, &vasApp, [&vasApp] { vasApp.shutdown(); });

    if (selftest) {
        const int secs = std::max(3, cli.value(selftestOpt).toInt());
        const QString shot = cli.value(shotOpt);
        auto *out = vasApp.outputManager();
        if (cli.isSet(recOpt)) {
            QTimer::singleShot(1000, out, [out] { out->startRecording(); });
            QTimer::singleShot((secs - 2) * 1000, out, [out] { out->stopRecording(); });
        }
        if (cli.isSet(vcamOpt))
            QTimer::singleShot(1000, out, [out] { out->setVirtualCameraEnabled(true); });
        // Exercise the switcher like an operator would.
        auto *sw = vasApp.switcherEngine();
        if (cli.isSet(ssrcOpt)) {
            const QString layout = cli.value(ssrcOpt);
            QTimer::singleShot(1500, sw, [sw, layout] {
                sw->setSsrcLayout(layout);
                for (int b = 0; b < 6; ++b)
                    sw->setSsrcBox(b, b);
                sw->hotCut(9);
            });
        } else {
            QTimer::singleShot(1500, sw, [sw] { sw->setPreview(1); sw->setTransitionType(QStringLiteral("wipe")); sw->autoTransition(); });
        }
        QTimer::singleShot(2200, sw, [sw] { sw->setDsk2OnAir(true); sw->setDsk1OnAir(true); sw->setPipOnAir(true); });
        // Capture by value: shot, out and sw go out of scope before the timer fires.
        QTimer::singleShot(secs * 1000, &app, [shot, out, sw, &engine, &vasApp] {
            auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
            if (win && !shot.isEmpty())
                win->grabWindow().save(shot);
            auto *mon = vasApp.systemMonitor();
            QJsonObject r{{"fps", mon->fps()},
                          {"renderMs", mon->renderMs()},
                          {"dropped", qint64(mon->droppedFrames())},
                          {"cpu", mon->cpuPercent()},
                          {"profile", vasApp.profile()},
                          {"format", vasApp.outputFormat()},
                          {"encoder", out->encoder()},
                          {"program", sw->program()},
                          {"recordings", QJsonValue::fromVariant(out->recordings())},
                          {"virtualCamera", out->virtualCamera()},
                          {"lastError", out->lastError()}};
            std::fprintf(stdout, "%s\n", QJsonDocument(r).toJson(QJsonDocument::Compact).constData());
            std::fflush(stdout);
            QCoreApplication::exit(mon->fps() > 0 ? 0 : 1);
        });
    }
    return app.exec();
}
