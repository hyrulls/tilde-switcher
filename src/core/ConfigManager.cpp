// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigManager.h"

#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QSqlDatabase>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

namespace vas {

QString ConfigManager::defaultPath()
{
    // Linux: ~/.local/share/TildeSwitcher  ·  Windows: %APPDATA%\TildeSwitcher
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/config.sqlite");
}

ConfigManager::ConfigManager(const QString &path, QObject *parent)
    : QObject(parent), m_path(path.isEmpty() ? defaultPath() : path),
      m_conn(QStringLiteral("vas-config-") + QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_conn);
    db.setDatabaseName(m_path);
    if (initialise(db))
        return;
    // The file is damaged (power cut, disk error, edited by hand). Without this every later
    // save would fail silently and the operator would lose settings each time. Keep the
    // damaged file for inspection and start a fresh one.
    db.close();
    const QString aside = m_path + QStringLiteral(".corrupt-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QFile::rename(m_path, aside);
    QFile::remove(m_path + QStringLiteral("-wal"));
    QFile::remove(m_path + QStringLiteral("-shm"));
    qWarning() << "[config] settings file was damaged; kept as" << aside << "and started with defaults";
    m_recovered = true;
    if (!initialise(db))
        qWarning() << "[config] cannot create" << m_path << db.lastError().text();
}

bool ConfigManager::initialise(QSqlDatabase &db)
{
    if (!db.open())
        return false;
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("PRAGMA quick_check")) || !q.next() || q.value(0).toString() != QLatin1String("ok"))
        return false;
    q.exec(QStringLiteral("PRAGMA journal_mode=WAL"));
    const bool ok = q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL, "
                                          "updated TEXT DEFAULT CURRENT_TIMESTAMP)"))
                    && q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT)"))
                    && q.exec(QStringLiteral("INSERT OR IGNORE INTO meta(key,value) VALUES('schema','1')"));
    return ok;
}

ConfigManager::~ConfigManager()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_conn, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_conn);
}

bool ConfigManager::isOpen() const { return QSqlDatabase::database(m_conn, false).isOpen(); }

QVariant ConfigManager::value(const QString &key, const QVariant &fallback) const
{
    QSqlQuery q(QSqlDatabase::database(m_conn, false));
    q.prepare(QStringLiteral("SELECT value FROM settings WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec() || !q.next())
        return fallback;
    const QJsonDocument doc = QJsonDocument::fromJson(q.value(0).toString().toUtf8());
    const QJsonValue v = doc.object().value(QStringLiteral("v"));
    return v.isUndefined() ? fallback : v.toVariant();
}

void ConfigManager::setValue(const QString &key, const QVariant &value)
{
    QJsonObject o;
    o.insert(QStringLiteral("v"), QJsonValue::fromVariant(value));
    QSqlQuery q(QSqlDatabase::database(m_conn, false));
    q.prepare(QStringLiteral("INSERT INTO settings(key,value,updated) VALUES(?,?,CURRENT_TIMESTAMP) "
                             "ON CONFLICT(key) DO UPDATE SET value=excluded.value, updated=CURRENT_TIMESTAMP"));
    q.addBindValue(key);
    q.addBindValue(QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)));
    if (!q.exec())
        qWarning() << "[config] write failed" << key << q.lastError().text();
}

void ConfigManager::remove(const QString &key)
{
    QSqlQuery q(QSqlDatabase::database(m_conn, false));
    q.prepare(QStringLiteral("DELETE FROM settings WHERE key = ?"));
    q.addBindValue(key);
    q.exec();
}

} // namespace vas
