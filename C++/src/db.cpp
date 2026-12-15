#include "db.h"
#include <QSqlError>
#include <QtGlobal>

Db::Db() {
    m_db = QSqlDatabase::addDatabase("QPSQL");
    m_db.setHostName(qEnvironmentVariable("PGHOST", "localhost"));
    bool ok = false;
    int port = qEnvironmentVariableIntValue("PGPORT", &ok);
    m_db.setPort(ok && port > 0 && port <= 65535 ? port : 5432);
    m_db.setDatabaseName(qEnvironmentVariable("PGDATABASE", "sport_rental"));
    m_db.setUserName(qEnvironmentVariable("PGUSER", "postgres"));
}

bool Db::open(const QString &password) {
    return m_db.open(m_db.userName(), password);
}

QString Db::error() const {
    if (!m_db.isValid()) return "Драйвер QPSQL не найден. Установите драйвер PostgreSQL для Qt.";
    return m_db.lastError().text();
}
