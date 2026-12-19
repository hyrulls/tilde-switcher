// SPDX-License-Identifier: GPL-3.0-or-later
// QML item that shows one FrameHub channel (program, preview, clean, mv0..mv6, mvclean).
#pragma once

#include <QImage>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace vas {

class FrameHub;

class VideoView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString channel READ channel WRITE setChannel NOTIFY channelChanged)

public:
    explicit VideoView(QQuickItem *parent = nullptr);
    static void setHub(FrameHub *hub);

    QString channel() const { return m_channel; }
    void setChannel(const QString &c);
    void paint(QPainter *painter) override;

signals:
    void channelChanged();

private slots:
    void onFrame(const QString &channel);

private:
    QString m_channel;
    QImage m_frame;
};

} // namespace vas
