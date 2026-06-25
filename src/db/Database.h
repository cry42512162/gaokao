#pragma once

#include <QSqlDatabase>
#include <QString>

class Database {
public:
    static Database& instance();

    bool initialize(const QString& dbPath);
    QSqlDatabase& connection();
    void close();

    // Transaction helpers
    bool beginTransaction();
    bool commit();
    bool rollback();

private:
    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool createTables();

    QSqlDatabase m_db;
    QString m_dbPath;
};
