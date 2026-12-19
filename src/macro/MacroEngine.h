// SPDX-License-Identifier: GPL-3.0-or-later
// Macro Engine (white paper 4.4 module 18): JSON-defined operation sequences.
// Built-in macros ship in resources; user macros are read from
// <data folder>/macros.json and survive upgrades.
#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

namespace vas {

class SwitcherEngine;
class AudioEngine;

class MacroEngine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList macros READ macros NOTIFY macrosChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString runningId READ runningId NOTIFY runningChanged)

public:
    MacroEngine(SwitcherEngine *sw, AudioEngine *audio, QObject *parent = nullptr);

    bool load(const QByteArray &json, QString *error = nullptr, bool append = false);
    void loadDefaults(const QString &userFile);
    Q_INVOKABLE bool run(const QString &id);
    Q_INVOKABLE void stop();

    QVariantList macros() const { return m_macros; }
    bool running() const { return !m_runningId.isEmpty(); }
    QString runningId() const { return m_runningId; }

    static QStringList knownOps();

signals:
    void macrosChanged();
    void runningChanged();
    void finished(const QString &id, bool completed);

private:
    void step();
    bool exec(const QVariantMap &s);

    SwitcherEngine *m_sw;
    AudioEngine *m_audio;
    QVariantList m_macros;
    QVariantList m_steps;
    int m_pc = 0;
    QString m_runningId;
    QTimer m_timer;
};

} // namespace vas
