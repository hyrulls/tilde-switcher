// SPDX-License-Identifier: GPL-3.0-or-later
#include "AkVirtualCamera.h"

#include <algorithm>
#include "platform/Platform.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPainter>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace vas {

static void hideConsole(QProcess &p)
{
#ifdef Q_OS_WIN
    p.setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments *a) { a->flags |= CREATE_NO_WINDOW; });
#else
    Q_UNUSED(p);
#endif
}

AkVirtualCamera::AkVirtualCamera(QObject *parent) : QObject(parent)
{
    m_writer = new AkVCamWriter;
    m_writer->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_writer, &QObject::deleteLater);
    connect(m_writer, &AkVCamWriter::finished, this, &AkVirtualCamera::stopped, Qt::QueuedConnection);
    m_thread.setObjectName(QStringLiteral("vas-vcam"));
    m_thread.start();
}

AkVirtualCamera::~AkVirtualCamera()
{
    stop();
    m_thread.quit();
    m_thread.wait();
}

QString AkVirtualCamera::managerPath()
{
    const QString overridePath = qEnvironmentVariable("VAS_AKVCAM_MANAGER");
    if (!overridePath.isEmpty())
        return QFileInfo::exists(overridePath) ? overridePath : QString();
#ifdef Q_OS_WIN
    QStringList dirs;
    QSettings reg(QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Webcamoid\\VirtualCamera"), QSettings::Registry64Format);
    const QString installed = reg.value(QStringLiteral("installPath")).toString();
    if (!installed.isEmpty())
        dirs << installed;
    dirs << qEnvironmentVariable("ProgramFiles") + QStringLiteral("/AkVirtualCamera")
         << qEnvironmentVariable("ProgramFiles(x86)") + QStringLiteral("/AkVirtualCamera");
    for (const QString &d : std::as_const(dirs)) {
        const QString exe = QDir(d).filePath(QStringLiteral("x64/AkVCamManager.exe"));
        if (QFileInfo::exists(exe))
            return QDir::toNativeSeparators(exe);
    }
#endif
    return {};
}

QString AkVirtualCamera::bundledInstaller()
{
    const QString p = QCoreApplication::applicationDirPath() + QStringLiteral("/vcam/akvirtualcamera-setup.exe");
    return QFileInfo::exists(p) ? p : QString();
}

QString AkVirtualCamera::settingsIni(QSize size, int fps, const QString &defaultFrame)
{
    // Format understood by "AkVCamManager load" (see akvirtualcamera share/config_example.ini).
    QString ini;
    ini += QStringLiteral("[Cameras]\ncameras/size = 1\n");
    ini += QStringLiteral("cameras/1/description = %1\n").arg(QLatin1String(kDeviceName));
    ini += QStringLiteral("cameras/1/id = %1\n").arg(QLatin1String(kDeviceId));
    ini += QStringLiteral("cameras/1/formats = 1\n\n");
    ini += QStringLiteral("[Formats]\nformats/size = 1\n");
    ini += QStringLiteral("formats/1/format = YUY2, RGB24\n");
    ini += QStringLiteral("formats/1/width = %1\nformats/1/height = %2\n").arg(size.width()).arg(size.height());
    ini += QStringLiteral("formats/1/fps = %1\n").arg(fps);
    if (!defaultFrame.isEmpty())
        ini += QStringLiteral("\n[General]\ndefault_frame = %1\n").arg(QString(defaultFrame).replace(QLatin1Char('\\'), QLatin1Char('/')));
    return ini;
}

bool AkVirtualCamera::listContainsDevice(const QByteArray &out)
{
    for (const QByteArray &line : out.split('\n'))
        if (line.trimmed() == kDeviceId)
            return true;
    return false;
}

bool AkVirtualCamera::installDriver(QString *error)
{
    const QString installer = bundledInstaller();
    if (installer.isEmpty()) {
        if (error)
            *error = QStringLiteral("Pemasang AkVirtualCamera tidak disertakan. Pasang secara manual dari github.com/webcamoid/akvirtualcamera/releases / "
                                    "AkVirtualCamera installer not bundled; install it from github.com/webcamoid/akvirtualcamera/releases");
        return false;
    }
    int code = -1;
    if (!platform::runElevatedAndWait(installer, {QStringLiteral("/S")}, &code)) {
        if (error)
            *error = QStringLiteral("Pemasangan dibatalkan atau ditolak / installation cancelled or denied");
        return false;
    }
    if (managerPath().isEmpty()) {
        if (error)
            *error = QStringLiteral("Pemacu tidak ditemui selepas pemasangan (kod %1) / driver not found after install").arg(code);
        return false;
    }
    return true;
}

bool AkVirtualCamera::ensureDevice(QSize size, int fps, QString *error)
{
    const QString mgr = managerPath();
    if (mgr.isEmpty()) {
        if (error)
            *error = QStringLiteral("AkVirtualCamera belum dipasang / not installed");
        return false;
    }
    QProcess list;
    hideConsole(list);
    list.start(mgr, {QStringLiteral("-p"), QStringLiteral("devices")});
    if (list.waitForFinished(15000) && listContainsDevice(list.readAllStandardOutput()))
        return true;

    // Create the camera. AkVCamManager asks for administrator rights itself (one UAC prompt).
    // It re-launches itself through the ANSI Windows API, so a user folder with letters
    // outside the ANSI code page could reach it mangled; use ProgramData in that case.
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#ifdef Q_OS_WIN
    const auto isAscii = [](const QString &s) {
        return std::all_of(s.cbegin(), s.cend(), [](QChar c) { return c.unicode() < 128; });
    };
    if (!isAscii(dataDir)) {
        const QString pd = qEnvironmentVariable("ProgramData", QStringLiteral("C:/ProgramData"));
        if (isAscii(pd))
            dataDir = QDir::fromNativeSeparators(pd) + QStringLiteral("/TildeSwitcher");
    }
#endif
    QDir().mkpath(dataDir);
    const QString idle = QDir(dataDir).filePath(QStringLiteral("tilde-vcam-idle.png"));
    if (!QFileInfo::exists(idle)) {
        QImage img(size, QImage::Format_RGB32);
        img.fill(QColor(12, 15, 26));
        QPainter p(&img);
        QFont f(QStringLiteral("Sans"));
        f.setBold(true);
        f.setPixelSize(size.height() / 14);
        p.setFont(f);
        p.setPen(Qt::white);
        const QImage mark = QImage(QStringLiteral(":/icons/tilde-switcher-mark.png"))
                                .scaledToHeight(size.height() / 5, Qt::SmoothTransformation);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(QPointF((size.width() - mark.width()) / 2.0, size.height() * 0.30), mark);
        p.drawText(QRect(0, int(size.height() * 0.56), size.width(), size.height() / 8), Qt::AlignCenter,
                   QStringLiteral("TILDE SWITCHER"));
        p.end();
        img.save(idle);
    }
    const QString iniPath = QDir(dataDir).filePath(QStringLiteral("akvcam.ini"));
    QFile ini(iniPath);
    if (!ini.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = QStringLiteral("Tidak dapat menulis %1").arg(iniPath);
        return false;
    }
    ini.write(settingsIni(size, fps, idle).toUtf8());
    ini.close();

    QProcess load;
    hideConsole(load);
    load.start(mgr, {QStringLiteral("load"), QDir::toNativeSeparators(iniPath)});
    if (!load.waitForFinished(180000) || load.exitCode() != 0) {
        if (error) {
            const QString detail = QString::fromLocal8Bit(load.readAllStandardError()).trimmed();
            *error = detail.isEmpty()
                         ? QStringLiteral("Kamera maya tidak dicipta. Tekan \"Ya\" pada tetingkap kebenaran Windows, kemudian cuba "
                                          "lagi. / The virtual camera was not created: allow the Windows permission prompt and try again.")
                         : QStringLiteral("Kamera maya tidak dapat dicipta / camera could not be created: %1").arg(detail);
        }
        return false;
    }
    list.start(mgr, {QStringLiteral("-p"), QStringLiteral("devices")});
    if (list.waitForFinished(15000) && listContainsDevice(list.readAllStandardOutput()))
        return true;
    if (error)
        *error = QStringLiteral("Kamera \"%1\" tidak muncul selepas dicipta").arg(QLatin1String(kDeviceName));
    return false;
}

bool AkVirtualCamera::start(QSize size, int fps, bool flip, QString *error)
{
    const QString mgr = managerPath();
    if (mgr.isEmpty()) {
        if (error)
            *error = QStringLiteral("AkVirtualCamera belum dipasang / not installed");
        return false;
    }
    const QStringList args = {QStringLiteral("stream"), QStringLiteral("-f"), QString::number(fps),
                              QLatin1String(kDeviceId), QStringLiteral("RGB32"),
                              QString::number(size.width()), QString::number(size.height())};
    QMetaObject::invokeMethod(m_writer, "open", Qt::BlockingQueuedConnection, Q_ARG(QString, mgr),
                              Q_ARG(QStringList, args), Q_ARG(QSize, size), Q_ARG(bool, flip));
    const bool ok = isRunning();
    if (!ok && error)
        *error = QStringLiteral("AkVCamManager stream tidak dapat dimulakan / could not start");
    return ok;
}

void AkVirtualCamera::stop()
{
    if (m_writer && m_thread.isRunning())
        QMetaObject::invokeMethod(m_writer, "close", Qt::BlockingQueuedConnection);
}

bool AkVirtualCamera::isRunning() const
{
    QMutexLocker l(&m_writer->mx);
    return m_writer->running;
}

void AkVirtualCamera::pushFrame(const QImage &img) { m_writer->offer(img); }

// ---------------------------------------------------------------------------

void AkVCamWriter::offer(const QImage &img)
{
    {
        QMutexLocker l(&mx);
        if (!running)
            return;
        m_latest = img; // a slow consumer gets the newest frame, never a growing queue
        if (m_pending)
            return;
        m_pending = true;
    }
    QMetaObject::invokeMethod(this, "writeLatest", Qt::QueuedConnection);
}

void AkVCamWriter::open(const QString &program, const QStringList &args, QSize size, bool flip)
{
    close();
    m_proc = new QProcess(this);
    hideConsole(*m_proc);
    m_proc->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    connect(m_proc, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
        bool wasRunning;
        {
            QMutexLocker l(&mx);
            wasRunning = running;
            running = false;
        }
        if (wasRunning)
            emit finished(QStringLiteral("AkVCamManager keluar dengan kod %1 / exited with code %1").arg(code));
    });
    m_proc->start(program, args);
    const bool ok = m_proc->waitForStarted(10000);
    QMutexLocker l(&mx);
    m_size = size;
    m_flip = flip;
    m_pending = false;
    running = ok;
    if (!ok)
        qWarning() << "[vcam] cannot start" << program << args << m_proc->errorString();
}

void AkVCamWriter::close()
{
    {
        QMutexLocker l(&mx);
        running = false;
        m_latest = QImage();
        m_pending = false;
    }
    if (m_proc) {
        m_proc->disconnect(this);
        m_proc->closeWriteChannel();
        if (!m_proc->waitForFinished(3000)) {
            m_proc->kill();
            m_proc->waitForFinished(2000);
        }
        delete m_proc;
        m_proc = nullptr;
    }
}

void AkVCamWriter::writeLatest()
{
    QImage img;
    QSize size;
    bool flip;
    {
        QMutexLocker l(&mx);
        m_pending = false;
        if (!running || !m_proc)
            return;
        img = m_latest;
        size = m_size;
        flip = m_flip;
    }
    if (img.isNull())
        return;
    const qint64 frameBytes = qint64(size.width()) * size.height() * 4;
    if (m_proc->bytesToWrite() > 2 * frameBytes)
        return; // the reader is behind: drop this frame instead of adding latency
    if (img.size() != size)
        img = img.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (img.format() != QImage::Format_RGB32)
        img = img.convertToFormat(QImage::Format_RGB32);
    if (flip)
        img = img.mirrored(false, true);
    // Format_RGB32 is B,G,R,X in memory on little-endian = AkVirtualCamera "RGB32" (BGRX).
    for (int y = 0; y < img.height(); ++y)
        m_proc->write(reinterpret_cast<const char *>(img.constScanLine(y)), img.width() * 4);
}

} // namespace vas
