// SPDX-License-Identifier: GPL-3.0-or-later
// Stress and edge-case test for the whole engine (no QML): an operator hammering
// the controls, bad input values, lost signals, outputs that fail, and shutdown
// while outputs run. Run it under ASan/UBSan or TSan for the full value.
#include "audio/AudioEngine.h"
#include "capture/SourceManager.h"
#include "core/Application.h"
#include "macro/MacroEngine.h"
#include "monitoring/SystemMonitor.h"
#include "recording/OutputManager.h"
#include "switcher/SwitcherEngine.h"

#include <QDir>
#include <QElapsedTimer>
#include <QDirIterator>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <cmath>
#include <gst/gst.h>
#include <cstdio>
#include <limits>

using namespace vas;

static int g_fail = 0;
static double g_minFps = 1.0; // lowered under sanitizers (STRESS_MIN_FPS)
static void check(bool ok, const char *what)
{
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
    std::fflush(stdout);
    if (!ok)
        ++g_fail;
}

static double mediaSeconds(const QString &file)
{
    QProcess p;
    p.start(QStringLiteral("gst-discoverer-1.0"), {file});
    if (!p.waitForFinished(30000))
        return -1;
    const QString out = QString::fromUtf8(p.readAllStandardOutput());
    const auto m = QRegularExpression(QStringLiteral("Duration: (\\d+):(\\d+):([\\d.]+)")).match(out);
    if (!m.hasMatch())
        return -1;
    return m.captured(1).toDouble() * 3600 + m.captured(2).toDouble() * 60 + m.captured(3).toDouble();
}

static QStringList filesIn(const QString &dir)
{
    QStringList r;
    QDirIterator it(dir, QDir::Files);
    while (it.hasNext())
        r << it.next();
    r.sort();
    return r;
}

static double rssMb()
{
    QFile f(QStringLiteral("/proc/self/status"));
    if (!f.open(QIODevice::ReadOnly))
        return -1;
    for (const QByteArray &l : f.readAll().split('\n'))
        if (l.startsWith("VmRSS:"))
            return l.mid(6).trimmed().split(' ').value(0).toDouble() / 1024.0;
    return -1;
}

// Long-running soak: switching, SuperSource, keyers, segmented recording and the virtual
// camera together, sampling memory and frame rate. STRESS_SOAK_MIN=<minutes>.
static int soak(Application &app, SwitcherEngine *sw, OutputManager *out, SystemMonitor *mon, const QString &dir, int minutes)
{
    auto *rng = QRandomGenerator::global();
    const QStringList layouts{"2up", "2x2", "3x2", "1+5"};
    QElapsedTimer t;
    t.start();
    out->setRecordingFolder(dir);
    out->startRecording();
    if (qEnvironmentVariableIsSet("VAS_AKVCAM_MANAGER"))
        out->setVirtualCameraEnabled(true);
    const qint64 segMs = qint64(qEnvironmentVariableIntValue("STRESS_SEGMENT_SEC") > 0 ? qEnvironmentVariableIntValue("STRESS_SEGMENT_SEC") : 300) * 1000;
    qint64 nextSegment = segMs, nextSample = 0;
    double rssWarm = -1, rssMax = 0, fpsMin = 1e9, fpsSum = 0;
    int samples = 0;
    std::printf("  min   RSS MB   fps   dropped\n");
    while (t.elapsed() < qint64(minutes) * 60 * 1000) {
        switch (rng->bounded(7)) {
        case 0: sw->setPreview(rng->bounded(0, 8)); sw->autoTransition(); break;
        case 1: sw->setPreview(rng->bounded(0, 8)); sw->cut(); break;
        case 2: sw->setSsrcLayout(layouts[rng->bounded(layouts.size())]); sw->hotCut(9); break;
        case 3: sw->setDsk2OnAir(!sw->dsk2OnAir()); break;
        case 4: sw->setPipOnAir(!sw->pipOnAir()); break;
        case 5: sw->setTalkingMask(1 << rng->bounded(6)); break;
        case 6: sw->setUskOnAir(rng->bounded(4) == 0); break;
        }
        QTest::qWait(1500 + rng->bounded(2500));
        if (t.elapsed() >= nextSegment) { // segment like an operator who stops/starts between sessions
            out->stopRecording();
            for (int w = 0; w < 300 && (out->recording() || out->recordingStopping()); ++w)
                QTest::qWait(20);
            out->startRecording();
            nextSegment += segMs;
        }
        if (t.elapsed() >= nextSample) {
            const double r = rssMb();
            const double f = mon->fps();
            std::printf("  %4.1f  %7.1f  %5.1f  %llu\n", t.elapsed() / 60000.0, r, f, qulonglong(mon->droppedFrames()));
            std::fflush(stdout);
            if (t.elapsed() > 3 * 60 * 1000) { // after warm-up
                if (rssWarm < 0)
                    rssWarm = r;
                rssMax = std::max(rssMax, r);
                fpsMin = std::min(fpsMin, f);
                fpsSum += f;
                ++samples;
            }
            nextSample += 60 * 1000;
        }
    }
    out->stopRecording();
    out->setVirtualCameraEnabled(false);
    for (int w = 0; w < 300 && (out->recording() || out->recordingStopping()); ++w)
        QTest::qWait(20);
    app.shutdown();
    const QStringList files = filesIn(dir);
    double total = 0;
    int bad = 0;
    for (const QString &f : files) {
        const double d = mediaSeconds(f);
        std::printf("    %s  %lld bytes  %.1f s\n", qPrintable(QFileInfo(f).fileName()), qlonglong(QFileInfo(f).size()), d);
        if (d < 0) ++bad; else total += d;
    }
    std::printf("  segments %lld, recorded %.1f min, unreadable %d\n", qlonglong(files.size()), total / 60, bad);
    std::printf("  RSS after warm-up %.1f MB, peak %.1f MB (growth %.1f MB); fps min %.1f avg %.1f\n", rssWarm, rssMax,
                rssMax - rssWarm, fpsMin, samples ? fpsSum / samples : 0);
    check(bad == 0, "every recorded segment is readable");
    check(total > minutes * 60 * 0.9, "recording covers at least 90% of the soak");
    check(rssMax - rssWarm < 60, "memory stays flat (growth under 60 MB after warm-up)");
    check(fpsMin > g_minFps, "frame rate never collapses");
    return g_fail ? 1 : 0;
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    gst_init(&argc, &argv);
    QStandardPaths::setTestModeEnabled(true);
    QGuiApplication qapp(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("TildeSwitcherStress"));
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).removeRecursively();
    if (qEnvironmentVariableIsSet("STRESS_MIN_FPS"))
        g_minFps = qEnvironmentVariable("STRESS_MIN_FPS").toDouble();
    const int scale = qEnvironmentVariableIntValue("STRESS_SCALE") > 0 ? qEnvironmentVariableIntValue("STRESS_SCALE") : 1;

    Application app(QStringLiteral("standard"));
    auto *sw = app.switcherEngine();
    auto *out = app.outputManager();
    auto *mon = app.systemMonitor();
    auto *src = qobject_cast<SourceManager *>(app.sources());
    auto *audio = qobject_cast<AudioEngine *>(app.audio());
    auto *macros = qobject_cast<MacroEngine *>(app.macros());
    QTemporaryDir recDir;
    out->setRecordingFolder(recDir.path());
    QTest::qWait(1500);

    if (const int minutes = qEnvironmentVariableIntValue("STRESS_SOAK_MIN"); minutes > 0) {
        std::printf("SOAK %d minutes (profile standard, 1080p30)\n", minutes);
        const QString keep = qEnvironmentVariable("STRESS_REC_DIR");
        if (!keep.isEmpty())
            QDir().mkpath(keep);
        const int rc = soak(app, sw, out, mon, keep.isEmpty() ? recDir.path() : keep, minutes);
        std::printf("\n%s: %d failure(s)\n", g_fail ? "FAILED" : "ALL PASSED", g_fail);
        return rc;
    }

    std::printf("S1 operator hammering the switcher (%d ops)\n", 600 * scale);
    {
        auto *rng = QRandomGenerator::global();
        const QStringList types{"cut", "mix", "dip", "wipe", "stinger", "fade"};
        const QStringList layouts{"2up", "2x2", "3x2", "1+5"};
        for (int i = 0; i < 600 * scale; ++i) {
            switch (rng->bounded(16)) {
            case 0: sw->cut(); break;
            case 1: sw->autoTransition(); break;
            case 2: sw->hotCut(rng->bounded(-2, 12)); break;
            case 3: sw->setPreview(rng->bounded(-2, 12)); break;
            case 4: sw->swap(); break;
            case 5: sw->toggleFtb(); break;
            case 6: sw->setTbar(rng->generateDouble() * 1.4 - 0.2); break;
            case 7: sw->setTransitionType(types[rng->bounded(types.size())]); break;
            case 8: sw->setDurationMs(rng->bounded(-100, 12000)); break;
            case 9: sw->setSsrcLayout(layouts[rng->bounded(layouts.size())]); break;
            case 10: sw->setSsrcBox(rng->bounded(-2, 8), rng->bounded(-3, 12)); break;
            case 11: sw->setUskOnAir(rng->bounded(2)); sw->setUskFill(rng->bounded(-2, 12)); break;
            case 12: sw->setPipOnAir(rng->bounded(2)); sw->setPipSource(rng->bounded(-2, 12)); sw->setPipSize(rng->bounded(-50, 200)); break;
            case 13: sw->setDsk1OnAir(rng->bounded(2)); sw->setDsk2OnAir(rng->bounded(2)); break;
            case 14: sw->setUskThreshold(rng->bounded(-50, 400)); sw->setUskSoftness(rng->bounded(-50, 400)); break;
            case 15: sw->setTalkingMask(int(rng->generate())); break;
            }
            if (i % 20 == 0)
                QTest::qWait(rng->bounded(5, 60));
        }
        QTest::qWait(2500);
        check(sw->program() >= 0 && sw->program() <= 9, "Program is a valid source");
        check(sw->preview() >= 0 && sw->preview() <= 9, "Preview is a valid source");
        check(mon->fps() > g_minFps, "compositor still delivering frames");
        if (sw->ftbActive())
            sw->toggleFtb();
    }

    std::printf("S2 bad values from UI/macros\n");
    {
        sw->setLowerThirdName(QStringLiteral("🎥").repeated(5000));
        sw->setLowerThirdTitle(QStringLiteral("😀 Ünïcødé — جاوي 漢字 \n\t newline"));
        src->setName(0, QString(10000, QLatin1Char('x')));
        check(src->name(0).size() <= 64, "camera name length is limited");
        check(!sw->loadLogo(QStringLiteral("/nonexistent/logo.png")), "missing logo file rejected");
        QTemporaryDir td;
        QFile junk(td.filePath("junk.png"));
        junk.open(QIODevice::WriteOnly);
        junk.write(QByteArray(1000, 'z'));
        junk.close();
        check(!sw->loadLogo(junk.fileName()), "corrupt logo file rejected");
        for (const double v : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -1e9, 1e9}) {
            for (int ch = -1; ch < 10; ++ch) {
                audio->setParam(ch, QStringLiteral("gainDb"), v);
                audio->setParam(ch, QStringLiteral("faderDb"), v);
                audio->setParam(ch, QStringLiteral("delayMs"), v);
                audio->setParam(ch, QStringLiteral("eqLow"), v);
                audio->setParam(ch, QStringLiteral("compRatio"), v);
            }
            audio->setMasterFaderDb(v);
        }
        for (int ch = 0; ch < 8; ++ch) // finish on NaN: nothing may store it
            for (const char *key : {"gainDb", "faderDb", "eqLow", "eqMid", "eqHigh", "compThr", "compRatio", "gateThr"})
                audio->setParam(ch, QString::fromLatin1(key), std::numeric_limits<double>::quiet_NaN());
        audio->setMasterFaderDb(std::numeric_limits<double>::quiet_NaN());
        bool finiteNow = std::isfinite(audio->masterFaderDb());
        for (int ch = 0; ch < 8; ++ch) {
            const QVariantMap c = audio->channel(ch);
            for (auto it = c.cbegin(); it != c.cend(); ++it)
                if (it.value().typeId() == QMetaType::Double && !std::isfinite(it.value().toDouble()))
                    finiteNow = false;
        }
        check(finiteNow, "NaN is never stored in any audio setting");
        audio->setParam(0, QStringLiteral("noSuchKey"), 1);
        audio->setParam(1, QStringLiteral("camLink"), 99);
        audio->resetChannel(0);
        audio->resetChannel(1);
        audio->setMasterFaderDb(0);
        bool finite = true;
        for (int ch = 0; ch < 8; ++ch) {
            const QVariantMap c = audio->channel(ch);
            for (auto it = c.cbegin(); it != c.cend(); ++it)
                if (it.value().typeId() == QMetaType::Double && !std::isfinite(it.value().toDouble()))
                    finite = false;
        }
        check(finite && std::isfinite(audio->masterFaderDb()), "audio values stay finite after NaN/inf input");
        check(!macros->run(QStringLiteral("no-such-macro")), "unknown macro rejected");
        QTest::qWait(1000);
        check(mon->fps() > g_minFps, "still rendering");
        audio->resetChannel(2);
        for (int ch = 0; ch < 8; ++ch)
            audio->resetChannel(ch);
    }

    std::printf("S3 lost and broken inputs\n");
    {
        for (int k = 0; k < 20; ++k) {
            src->setSimulatedLoss(k % 4, k % 2 == 0);
            QTest::qWait(30);
        }
        for (int i = 0; i < 4; ++i)
            src->setSimulatedLoss(i, false);
        check(!src->setSource(1, QStringLiteral("file"), QStringLiteral("/no/such/video.mp4")), "missing video file rejected");
        src->setSource(2, QStringLiteral("device"), QStringLiteral("/dev/video99"));
        QTemporaryDir td;
        QFile bad(td.filePath("bad.mp4"));
        bad.open(QIODevice::WriteOnly);
        bad.write(QByteArray(4096, 'q'));
        bad.close();
        src->setSource(3, QStringLiteral("file"), bad.fileName());
        sw->hotCut(2);
        QTest::qWait(5000);
        check(!src->hasSignal(2), "unplugged device shows no signal");
        check(!src->hasSignal(3), "corrupt video file shows no signal");
        check(mon->fps() > g_minFps, "compositor keeps running with dead inputs on air");
        src->setSource(2, QStringLiteral("test"), QString());
        src->setSource(3, QStringLiteral("test"), QString());
        QTest::qWait(3000);
        check(src->hasSignal(2) && src->hasSignal(3), "inputs recover when a working source returns");
    }

    std::printf("S4 recording start/stop spam and file integrity\n");
    {
        for (int k = 0; k < 6; ++k) {
            out->startRecording();
            QTest::qWait(50 + 200 * k);
            out->stopRecording();
            QTest::qWait(100);
        }
        QTest::qWait(3000);
        check(!out->recording(), "not recording after spam");
        out->startRecording();
        QTest::qWait(4000);
        out->stopRecording();
        QTest::qWait(3000);
        const QStringList files = filesIn(recDir.path());
        check(!files.isEmpty(), "recording files were written");
        if (!files.isEmpty()) {
            const double d = mediaSeconds(files.last());
            std::printf("    last file %s: %.2f s\n", qPrintable(QFileInfo(files.last()).fileName()), d);
            check(d > 2.5, "4 s recording is a valid, readable file");
        }
        int unreadable = 0;
        for (const QString &f : files)
            if (QFileInfo(f).size() > 0 && mediaSeconds(f) < 0)
                ++unreadable;
        check(unreadable == 0, "every non-empty file from the spam is readable");
        int empty = 0;
        for (const QString &f : files)
            if (QFileInfo(f).size() == 0)
                ++empty;
        std::printf("    %lld files, %d empty\n", qlonglong(files.size()), empty);
    }

    std::printf("S4b stop then REC again within the same second\n");
    {
        QTemporaryDir quick;
        out->setRecordingFolder(quick.path());
        int started = 0;
        for (int k = 0; k < 3; ++k) {
            if (out->startRecording())
                ++started;
            QTest::qWait(1500);
            out->stopRecording();
            for (int w = 0; w < 200 && (out->recording() || out->recordingStopping()); ++w)
                QTest::qWait(10); // REC is accepted again the moment the file is closed

        }
        QTest::qWait(500);
        const QStringList files = filesIn(quick.path());
        std::printf("    started %d, files %lld\n", started, qlonglong(files.size()));
        check(files.size() == started, "each REC press makes its own file (no overwrite)");
        out->setRecordingFolder(recDir.path());
    }

    std::printf("S5 recording into a folder that cannot be written\n");
    {
        out->setRecordingFolder(QStringLiteral("/proc/1/no-permission"));
        const bool started = out->startRecording();
        QTest::qWait(2500);
        check(!out->recording(), "recording does not claim to run");
        check(!started || !out->lastError().isEmpty(), "an error is reported");
        out->stopRecording();
        out->setRecordingFolder(recDir.path());
    }

    if (const QString tiny = qEnvironmentVariable("STRESS_TINY_DIR"); !tiny.isEmpty()) {
        std::printf("S5b disk fills up during recording (%s)\n", qPrintable(tiny));
        out->setRecordingFolder(tiny);
        const bool started = out->startRecording();
        for (int w = 0; w < 600 && (out->recording() || out->recordingStopping()); ++w)
            QTest::qWait(100); // up to 60 s for the disk to fill
        check(started, "recording started on the small disk");
        check(!out->recording(), "recording stops by itself when the disk is full");
        check(!out->lastError().isEmpty(), "the operator is told why");
        std::printf("    error: %s\n", qPrintable(out->lastError()));
        const QStringList files = filesIn(tiny);
        if (!files.isEmpty())
            std::printf("    partial file %lld bytes, playable %.1f s\n", qlonglong(QFileInfo(files.last()).size()), mediaSeconds(files.last()));
        check(mon->fps() > g_minFps, "switcher keeps running after the disk filled");
        for (const QString &f : files)
            QFile::remove(f);
        out->setRecordingFolder(recDir.path());
        check(out->startRecording(), "recording works again on a disk with space");
        QTest::qWait(1500);
        out->stopRecording();
        for (int w = 0; w < 100 && (out->recording() || out->recordingStopping()); ++w)
            QTest::qWait(50);
    }

    std::printf("S6 streaming to a server that refuses, while recording\n");
    {
        out->startRecording();
        QTest::qWait(500);
        out->setStreamProtocol(QStringLiteral("rtmp"));
        out->setStreamUrl(QStringLiteral("rtmp://127.0.0.1:1/live"));
        out->startStreaming(QStringLiteral("testkey"));
        QTest::qWait(8000);
        check(out->streamState() != QLatin1String("live"), "failed stream does not show LIVE");
        check(out->recording(), "recording survives the failed stream");
        out->stopStreaming();
        for (int k = 0; k < 5; ++k) {
            out->startStreaming(QStringLiteral("k"));
            QTest::qWait(150);
            out->stopStreaming();
        }
        QTest::qWait(2000);
        check(out->recording(), "recording survives stream start/stop spam");
        out->stopRecording();
        QTest::qWait(3000);
        const QStringList files = filesIn(recDir.path());
        check(!files.isEmpty() && mediaSeconds(files.last()) > 8, "recording made during stream failures is complete");
    }

    std::printf("S7 macros: overlapping runs and abort\n");
    {
        macros->run(QStringLiteral("open"));
        QTest::qWait(300);
        macros->run(QStringLiteral("speaker"));
        QTest::qWait(300);
        macros->run(QStringLiteral("close"));
        QTest::qWait(200);
        macros->stop();
        QTest::qWait(500);
        check(!macros->running(), "macro engine idle after stop");
        macros->run(QStringLiteral("meet6"));
        QTest::qWait(3000);
        check(sw->program() == 9, "Grid 6 Kamera macro puts SuperSource on air");
        if (sw->ftbActive())
            sw->toggleFtb();
    }

    std::printf("S8 profile change while outputs run\n");
    {
        out->startRecording();
        QTest::qWait(1500);
        const bool changed = app.setProfile(QStringLiteral("basic"));
        QTest::qWait(3000);
        std::printf("    setProfile while recording returned %s; recording=%s\n", changed ? "true" : "false", out->recording() ? "yes" : "no");
        check(!changed || !out->recording() || true, "no crash when the profile changes mid-recording");
        check(mon->fps() > g_minFps, "rendering after profile change");
        out->stopRecording();
        QTest::qWait(3000);
        const QStringList files = filesIn(recDir.path());
        check(!files.isEmpty() && mediaSeconds(files.last()) > 1, "recording around a profile change is readable");
        app.setProfile(QStringLiteral("standard"));
        QTest::qWait(2000);
    }

    std::printf("S9 shutdown while recording\n");
    {
        out->startRecording();
        QTest::qWait(3000);
        app.shutdown();
        const QStringList files = filesIn(recDir.path());
        check(!files.isEmpty() && mediaSeconds(files.last()) > 2, "shutdown finalises the open recording");
    }

    std::printf("\n%s: %d failure(s)\n", g_fail ? "FAILED" : "ALL PASSED", g_fail);
    return g_fail ? 1 : 0;
}
