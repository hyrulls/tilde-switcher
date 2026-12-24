// SPDX-License-Identifier: GPL-3.0-or-later
// FrameHub: thread-safe mailbox between the compositor thread and its
// consumers (QML monitors, recording, streaming, virtual camera).
#pragma once

#include <QHash>
#include <QImage>
#include <QMutex>
#include <QRecursiveMutex>
#include <QObject>
#include <QSet>
#include <functional>

namespace vas {

class FrameHub : public QObject
{
    Q_OBJECT
public:
    using Sink = std::function<void(const QImage &)>;

    explicit FrameHub(QObject *parent = nullptr) : QObject(parent) {}

    // Called from the compositor thread.
    void publish(const QString &channel, const QImage &img)
    {
        QList<Sink> sinks;
        bool notify = false;
        {
            QMutexLocker l(&m_mx);
            m_frames.insert(channel, img);
            sinks = m_sinks.values(channel);
            if (!m_pending.contains(channel)) {
                m_pending.insert(channel);
                notify = true;
            }
        }
        {
            // Held while sinks run so removeSink() can wait for a delivery in progress:
            // the owner deletes the sink's target (an output session) right after removing it.
            QMutexLocker delivering(&m_deliverMx);
            for (const Sink &s : std::as_const(sinks))
                s(img);
        }
        if (notify)
            emit frameReady(channel); // queued to the GUI thread
    }

    // Called from the GUI thread by viewers.
    QImage take(const QString &channel)
    {
        QMutexLocker l(&m_mx);
        m_pending.remove(channel);
        return m_frames.value(channel);
    }

    QImage peek(const QString &channel) const
    {
        QMutexLocker l(&m_mx);
        return m_frames.value(channel);
    }

    bool hasSinks(const QString &channel) const
    {
        QMutexLocker l(&m_mx);
        return m_sinks.contains(channel);
    }

    int addSink(const QString &channel, Sink sink)
    {
        QMutexLocker l(&m_mx);
        const int id = ++m_nextId;
        m_sinkIds.insert(id, channel);
        m_byId.insert(id, sink);
        rebuild(channel);
        return id;
    }

    void removeSink(int id)
    {
        {
            QMutexLocker l(&m_mx);
            const QString ch = m_sinkIds.take(id);
            m_byId.remove(id);
            rebuild(ch);
        }
        // Wait until no publish() is still calling the sink we just removed. After this
        // returns the sink is never called again, so its target can be destroyed safely.
        QMutexLocker wait(&m_deliverMx);
    }

signals:
    void frameReady(const QString &channel);

private:
    void rebuild(const QString &ch)
    {
        m_sinks.remove(ch);
        for (auto it = m_sinkIds.cbegin(); it != m_sinkIds.cend(); ++it)
            if (it.value() == ch)
                m_sinks.insert(ch, m_byId.value(it.key()));
    }

    mutable QMutex m_mx;
    QRecursiveMutex m_deliverMx; // recursive: a sink may publish to another channel
    QHash<QString, QImage> m_frames;
    QSet<QString> m_pending;
    QMultiHash<QString, Sink> m_sinks;
    QHash<int, QString> m_sinkIds;
    QHash<int, Sink> m_byId;
    int m_nextId = 0;
};

} // namespace vas
