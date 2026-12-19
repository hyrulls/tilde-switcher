// SPDX-License-Identifier: GPL-3.0-or-later
// Input Manager + Video Capture + Decoder (white paper 4.4 modules 2–4).
// Every input slot runs its own GStreamer pipeline ending in an appsink that
// delivers normalised BGRx frames at the Program size. A broken input never
// takes the switcher down: errors mark the slot as "no signal" and the slot is
// rebuilt automatically (reconnect).
#pragma once

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QImage>
#include <QMutex>
#include <QSize>
#include <QTimer>
#include <array>
#include <memory>

#include "core/Types.h"

typedef struct _GstElement GstElement;

namespace vas {

class DeviceDiscovery;

class SourceManager : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QStringList names READ names NOTIFY slotsChanged)
    Q_PROPERTY(int signalMask READ signalMask NOTIFY slotsChanged)
public:
    enum Roles {
        IndexRole = Qt::UserRole + 1,
        BusRole,
        NameRole,
        KindRole,
        DetailRole,
        FormatRole,
        SignalRole,
        AvailableRole,
        SimulatedLossRole,
    };

    struct Frame {
        QImage image;
        bool signal = false;
    };

    explicit SourceManager(DeviceDiscovery *devices, QObject *parent = nullptr);
    ~SourceManager() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // kind: "test" | "device" | "file" | "image"; param = device id or local file path
    Q_INVOKABLE bool setSource(int slot, const QString &kind, const QString &param);
    Q_INVOKABLE void setName(int slot, const QString &name);
    Q_INVOKABLE void setSimulatedLoss(int slot, bool lost);
    Q_INVOKABLE QString name(int slot) const;
    Q_INVOKABLE bool hasSignal(int slot) const;

    void configure(QSize size, int fps, int cameras);
    QSize frameSize() const { return m_size; }
    void setGeneratorLabels(const QString &mp1Title, const QString &mp1Subtitle, const QString &noSignal);

    // Thread-safe: latest frame for a source (generators are rendered on demand).
    Frame frame(int slot);
    Q_INVOKABLE QString kind(int slot) const;
    Q_INVOKABLE QString param(int slot) const;

    QStringList names() const;
    int signalMask() const;

signals:
    void sourceStatusChanged(int slot, bool signal);
    void slotsChanged();

private:
    struct Slot;
    void buildSlot(int i);
    void teardownSlot(int i);
    void pollBuses();
    void onFrame(int i, quint64 generation, const QImage &img, const QString &fmt);
    void emitRow(int i);
    QImage renderGenerator(int i, qint64 ms);
    QImage renderNoSignal(int i, qint64 ms);

    DeviceDiscovery *m_devices;
    std::array<std::unique_ptr<Slot>, kSourceCount> m_slots;
    mutable QMutex m_mx;
    QSize m_size{1280, 720};
    int m_fps = 30;
    int m_cameras = 6;
    QTimer m_busTimer;
    QElapsedTimer m_clock;
    QImage m_bars;
    QImage m_mp1Cache;
    qint64 m_mp1At = -1000;
    std::array<QImage, kSourceCount> m_slateCache;
    std::array<int, kSourceCount> m_slatePhase{};
    QString m_mp1Title = QStringLiteral("VIRTUAL ATEM STUDIO");
    QString m_mp1Subtitle = QStringLiteral("Siaran akan bermula sebentar lagi");
    QString m_noSignal = QStringLiteral("TIADA SIGNAL");

    friend struct SinkCallbacks;
};

} // namespace vas
