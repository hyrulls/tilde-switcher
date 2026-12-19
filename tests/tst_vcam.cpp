// SPDX-License-Identifier: GPL-3.0-or-later
// Exercises the Windows virtual-camera protocol (AkVirtualCamera) against a stand-in
// AkVCamManager, so the command line, the camera settings file and the raw frame
// stream are verified on every platform where Python is available.
#include "virtual_camera/AkVirtualCamera.h"
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

using namespace vas;

static const char *kFakeManager = R"PY(#!/usr/bin/env python3
import os, sys
state = os.environ["FAKE_STATE"]
args = sys.argv[1:]
with open(state + "/calls.log", "a") as f: f.write(" ".join(args) + "\n")
if args[:2] == ["-p", "devices"]:
    if os.path.exists(state + "/device"): print(open(state + "/device").read())
    sys.exit(0)
if args[:1] == ["load"]:
    ini = open(args[1]).read()
    ok = "cameras/1/id = VirtualATEMStudio" in ini and "formats/1/width = 1280" in ini
    if ok: open(state + "/device", "w").write("VirtualATEMStudio")
    sys.exit(0 if ok else 3)
if args[:1] == ["stream"]:
    expected = ["stream", "-f", "30", "VirtualATEMStudio", "RGB32", "1280", "720"]
    if args != expected: sys.exit(4)
    total, first = 0, b""
    while True:
        chunk = sys.stdin.buffer.read(65536)
        if not chunk: break
        if len(first) < 16: first += chunk[:16 - len(first)]
        total += len(chunk)
    open(state + "/stream", "w").write("%d %s" % (total, first.hex()))
    sys.exit(0)
sys.exit(2)
)PY";

class TstVcam : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;

private slots:
    void initTestCase()
    {
#ifdef Q_OS_WIN
        QSKIP("Stand-in manager is a Python script; the real driver is used on Windows");
#endif
        if (QStandardPaths::findExecutable("python3").isEmpty())
            QSKIP("python3 not available");
        QStandardPaths::setTestModeEnabled(true);
        const QString mgr = dir.filePath("AkVCamManager");
        QFile f(mgr);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(kFakeManager);
        f.close();
        f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        qputenv("VAS_AKVCAM_MANAGER", mgr.toLocal8Bit());
        qputenv("FAKE_STATE", dir.path().toLocal8Bit());
    }

    void settingsFile()
    {
        const QString ini = AkVirtualCamera::settingsIni({1280, 720}, 30, "C:\\idle.png");
        QVERIFY(ini.contains("cameras/1/description = Virtual ATEM Studio"));
        QVERIFY(ini.contains("cameras/1/id = VirtualATEMStudio"));
        QVERIFY(ini.contains("formats/1/fps = 30"));
        QVERIFY(ini.contains("default_frame = C:/idle.png"));
        QVERIFY(AkVirtualCamera::listContainsDevice("AkVCamVideoDevice0\r\nVirtualATEMStudio\r\n"));
        QVERIFY(!AkVirtualCamera::listContainsDevice("AkVCamVideoDevice0\n"));
    }

    void createsDeviceOnce()
    {
        QString err;
        QVERIFY2(AkVirtualCamera::ensureDevice({1280, 720}, 30, &err), qPrintable(err));
        QVERIFY2(AkVirtualCamera::ensureDevice({1280, 720}, 30, &err), qPrintable(err)); // already there
        QFile log(dir.filePath("calls.log"));
        QVERIFY(log.open(QIODevice::ReadOnly));
        const QString calls = QString::fromUtf8(log.readAll());
        QCOMPARE(calls.count("load "), 1); // one UAC prompt at most
    }

    void streamsRawFrames_data()
    {
        QTest::addColumn<bool>("flip");
        QTest::newRow("normal") << false;
        QTest::newRow("flipped") << true;
    }
    void streamsRawFrames()
    {
        QFETCH(bool, flip);
        QFile::remove(dir.filePath("stream"));
        AkVirtualCamera cam;
        QString err;
        QVERIFY2(cam.start({1280, 720}, 30, flip, &err), qPrintable(err));
        // Program-sized frame (1080p): red top half, blue bottom half.
        QImage img(1920, 1080, QImage::Format_RGB32);
        img.fill(Qt::blue);
        for (int y = 0; y < 540; ++y)
            for (int x = 0; x < 1920; ++x)
                img.setPixel(x, y, qRgb(255, 0, 0));
        for (int i = 0; i < 6; ++i) {
            cam.pushFrame(img);
            QTest::qWait(60);
        }
        QTRY_VERIFY_WITH_TIMEOUT(true, 200);
        cam.stop();
        QFile out(dir.filePath("stream"));
        QTRY_VERIFY_WITH_TIMEOUT(out.exists(), 5000);
        QVERIFY(out.open(QIODevice::ReadOnly));
        const QList<QByteArray> parts = out.readAll().split(' ');
        const qint64 bytes = parts[0].toLongLong();
        const qint64 frame = 1280LL * 720 * 4;
        QVERIFY2(bytes >= frame && bytes % frame == 0, qPrintable(QString::number(bytes)));
        // First pixel, BGRX: red = 00 00 ff ff, blue = ff 00 00 ff
        QCOMPARE(parts[1].left(8), flip ? QByteArray("ff0000ff") : QByteArray("0000ffff"));
    }
};

QTEST_MAIN(TstVcam)
#include "tst_vcam.moc"
