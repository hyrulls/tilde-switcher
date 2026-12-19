// SPDX-License-Identifier: GPL-3.0-or-later
#include "MacroEngine.h"
#include "audio/AudioEngine.h"
#include "switcher/SwitcherEngine.h"

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

namespace vas {

QStringList MacroEngine::knownOps()
{
    return {"preview", "program", "cut", "auto", "type", "duration", "wipe", "wait", "usk", "uskFill", "uskMode",
            "pip", "pipSource", "pipCorner", "dsk1", "dsk2", "ftb", "independentAudio", "audioFollowVideo",
            "ssrcLayout", "ssrcBox", "ssrcLabels", "ssrcHighlight"};
}

MacroEngine::MacroEngine(SwitcherEngine *sw, AudioEngine *audio, QObject *parent) : QObject(parent), m_sw(sw), m_audio(audio)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &MacroEngine::step);
}

bool MacroEngine::load(const QByteArray &json, QString *error, bool append)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (!doc.isArray()) {
        if (error)
            *error = pe.errorString();
        return false;
    }
    QVariantList list = append ? m_macros : QVariantList{};
    const QStringList ops = knownOps();
    for (const QVariant &v : doc.array().toVariantList()) {
        QVariantMap m = v.toMap();
        if (m.value("id").toString().isEmpty())
            continue;
        bool ok = true;
        for (const QVariant &s : m.value("steps").toList())
            if (!ops.contains(s.toMap().value("op").toString())) {
                ok = false;
                if (error)
                    *error = QStringLiteral("unknown op in %1").arg(m.value("id").toString());
            }
        if (ok)
            list.append(m);
    }
    m_macros = list;
    emit macrosChanged();
    return true;
}

void MacroEngine::loadDefaults(const QString &userFile)
{
    QFile f(QStringLiteral(":/macros/default.json"));
    if (f.open(QIODevice::ReadOnly))
        load(f.readAll());
    QFile u(userFile);
    if (u.open(QIODevice::ReadOnly)) {
        QString err;
        if (!load(u.readAll(), &err, true))
            qWarning() << "[macro] user macros ignored:" << err;
    }
}

bool MacroEngine::run(const QString &id)
{
    if (running())
        return false;
    for (const QVariant &v : std::as_const(m_macros)) {
        const QVariantMap m = v.toMap();
        if (m.value("id").toString() == id) {
            m_steps = m.value("steps").toList();
            m_pc = 0;
            m_runningId = id;
            emit runningChanged();
            step();
            return true;
        }
    }
    return false;
}

void MacroEngine::stop()
{
    if (!running())
        return;
    m_timer.stop();
    const QString id = m_runningId;
    m_runningId.clear();
    emit runningChanged();
    emit finished(id, false);
}

void MacroEngine::step()
{
    while (running() && m_pc < m_steps.size()) {
        const QVariantMap s = m_steps[m_pc++].toMap();
        if (s.value("op").toString() == QLatin1String("wait")) {
            m_timer.start(std::max(0, s.value("ms").toInt()));
            return;
        }
        exec(s);
    }
    if (running()) {
        const QString id = m_runningId;
        m_runningId.clear();
        emit runningChanged();
        emit finished(id, true);
    }
}

bool MacroEngine::exec(const QVariantMap &s)
{
    const QString op = s.value("op").toString();
    const bool on = s.value("on").toBool();
    const int src = s.value("src").toInt();
    if (op == QLatin1String("preview")) m_sw->setPreview(src);
    else if (op == QLatin1String("program")) m_sw->hotCut(src);
    else if (op == QLatin1String("cut")) m_sw->cut();
    else if (op == QLatin1String("auto")) m_sw->autoTransition();
    else if (op == QLatin1String("type")) m_sw->setTransitionType(s.value("value").toString());
    else if (op == QLatin1String("duration")) m_sw->setDurationMs(s.value("ms").toInt());
    else if (op == QLatin1String("wipe")) m_sw->setWipePattern(s.value("value").toString());
    else if (op == QLatin1String("usk")) m_sw->setUskOnAir(on);
    else if (op == QLatin1String("uskFill")) m_sw->setUskFill(src);
    else if (op == QLatin1String("uskMode")) m_sw->setUskMode(s.value("value").toString());
    else if (op == QLatin1String("pip")) m_sw->setPipOnAir(on);
    else if (op == QLatin1String("pipSource")) m_sw->setPipSource(src);
    else if (op == QLatin1String("pipCorner")) m_sw->setPipCorner(s.value("value").toString());
    else if (op == QLatin1String("dsk1")) m_sw->setDsk1OnAir(on);
    else if (op == QLatin1String("dsk2")) m_sw->setDsk2OnAir(on);
    else if (op == QLatin1String("ftb")) {
        if (m_sw->ftbActive() != on)
            m_sw->toggleFtb();
    } else if (op == QLatin1String("independentAudio") && m_audio) m_audio->independentAudio();
    else if (op == QLatin1String("audioFollowVideo") && m_audio) m_audio->audioFollowVideo();
    else if (op == QLatin1String("ssrcLayout")) m_sw->setSsrcLayout(s.value("value").toString());
    else if (op == QLatin1String("ssrcBox")) m_sw->setSsrcBox(s.value("box").toInt(), s.value("src", -1).toInt());
    else if (op == QLatin1String("ssrcLabels")) m_sw->setSsrcLabels(on);
    else if (op == QLatin1String("ssrcHighlight")) m_sw->setSsrcHighlight(on);
    else return false;
    return true;
}

} // namespace vas
