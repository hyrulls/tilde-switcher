// SPDX-License-Identifier: GPL-3.0-or-later
#include "VideoView.h"
#include "FrameHub.h"

#include <QPainter>
#include <QPointer>

namespace vas {

static QPointer<FrameHub> s_hub;

void VideoView::setHub(FrameHub *hub) { s_hub = hub; }

VideoView::VideoView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setOpaquePainting(true);
    setFillColor(Qt::black);
    if (s_hub)
        connect(s_hub, &FrameHub::frameReady, this, &VideoView::onFrame, Qt::QueuedConnection);
}

void VideoView::setChannel(const QString &c)
{
    if (c == m_channel)
        return;
    m_channel = c;
    if (s_hub)
        m_frame = s_hub->take(c); // take() re-arms notifications published before this view existed
    emit channelChanged();
    update();
}

void VideoView::onFrame(const QString &channel)
{
    if (channel != m_channel || !s_hub)
        return;
    m_frame = s_hub->take(channel); // always consume so the hub keeps notifying
    if (isVisible())
        update();
}

void VideoView::paint(QPainter *p)
{
    if (m_frame.isNull())
        return;
    const QSizeF box = size();
    QSizeF s = m_frame.size();
    s.scale(box, Qt::KeepAspectRatio);
    const QRectF r((box.width() - s.width()) / 2, (box.height() - s.height()) / 2, s.width(), s.height());
    p->setRenderHint(QPainter::SmoothPixmapTransform, box.width() < m_frame.width());
    p->drawImage(r, m_frame);
}

} // namespace vas
