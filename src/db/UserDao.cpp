#include "db/UserDao.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

UserDao::UserDao(QSqlDatabase& db) : m_db(db) {}

std::optional<User> UserDao::findById(int id) {
    QSqlQuery query(m_db);
    query.prepare("SELECT id, username, password_hash, salt, role, display_name, "
                  "primary_subject, secondary_subject1, secondary_subject2, created_at "
                  "FROM users WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        return rowToUser(query);
    }
    return std::nullopt;
}

std::optional<User> UserDao::findByUsername(const QString& username) {
    QSqlQuery query(m_db);
    query.prepare("SELECT id, username, password_hash, salt, role, display_name, "
                  "primary_subject, secondary_subject1, secondary_subject2, created_at "
                  "FROM users WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next()) {
        return rowToUser(query);
    }
    return std::nullopt;
}

QVector<User> UserDao::findAll() {
    QVector<User> result;
    QSqlQuery query(m_db);
    query.exec("SELECT id, username, password_hash, salt, role, display_name, "
               "primary_subject, secondary_subject, created_at "
               "FROM users ORDER BY id");

    while (query.next()) {
        result.append(rowToUser(query));
    }
    return result;
}

bool UserDao::insert(User& user) {
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO users (username, password_hash, salt, role, display_name, "
                  "primary_subject, secondary_subject1, secondary_subject2) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(user.username);
    query.addBindValue(user.passwordHash);
    query.addBindValue(user.salt);
    query.addBindValue(user.role);
    query.addBindValue(user.displayName);
    query.addBindValue(user.primarySubject);
    query.addBindValue(user.secondarySubject1);
    query.addBindValue(user.secondarySubject2);

    if (!query.exec()) {
        qWarning() << "UserDao::insert failed:" << query.lastError().text();
        return false;
    }

    user.id = query.lastInsertId().toInt();
    user.createdAt = QDateTime::currentDateTime();
    return true;
}

bool UserDao::update(const User& user) {
    QSqlQuery query(m_db);
    query.prepare("UPDATE users SET password_hash=?, salt=?, role=?, display_name=?, "
                  "primary_subject=?, secondary_subject1=?, secondary_subject2=? "
                  "WHERE id=?");
    query.addBindValue(user.passwordHash);
    query.addBindValue(user.salt);
    query.addBindValue(user.role);
    query.addBindValue(user.displayName);
    query.addBindValue(user.primarySubject);
    query.addBindValue(user.secondarySubject1);
    query.addBindValue(user.secondarySubject2);
    query.addBindValue(user.id);

    if (!query.exec()) {
        qWarning() << "UserDao::update failed:" << query.lastError().text();
        return false;
    }
    return true;
}

bool UserDao::remove(int id) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM users WHERE id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        qWarning() << "UserDao::remove failed:" << query.lastError().text();
        return false;
    }
    return true;
}

bool UserDao::usernameExists(const QString& username) {
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM users WHERE username = ?");
    query.addBindValue(username);
    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    return false;
}

User UserDao::rowToUser(const QSqlQuery& query) const {
    User u;
    u.id              = query.value(0).toInt();
    u.username        = query.value(1).toString();
    u.passwordHash    = query.value(2).toString();
    u.salt            = query.value(3).toString();
    u.role            = query.value(4).toString();
    u.displayName     = query.value(5).toString();
    u.primarySubject   = query.value(6).toString();
    u.secondarySubject1 = query.value(7).toString();
    u.secondarySubject2 = query.value(8).toString();
    u.createdAt        = query.value(9).toDateTime();
    return u;
}
