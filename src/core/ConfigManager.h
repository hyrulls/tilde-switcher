// SPDX-License-Identifier: GPL-3.0-or-later
// Configuration Manager (white paper 4.4 module 20, 11.6–11.7).
// SQLite key/value store in the user's data folder — never in the install folder,
// so settings survive upgrades and a normal uninstall.
#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariant>

namespace vas {

class ConfigManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString databasePath READ databasePath CONSTANT)
public:
    explicit ConfigManager(const QString &path = {}, QObject *parent = nullptr);
    ~ConfigManager() override;

    Q_INVOKABLE QVariant value(const QString &key, const QVariant &fallback = {}) const;
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    Q_INVOKABLE void remove(const QString &key);
    QString databasePath() const { return m_path; }
    bool isOpen() const;
    bool recoveredFromDamage() const { return m_recovered; } // damaged file was set aside this session

    static QString defaultPath();

private:
    bool initialise(class QSqlDatabase &db);
    QString m_path;
    QString m_conn;
    bool m_recovered = false;
};

} // namespace vas
