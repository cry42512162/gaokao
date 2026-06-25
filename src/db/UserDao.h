#pragma once

#include "models/User.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class UserDao {
public:
    explicit UserDao(QSqlDatabase& db);

    std::optional<User> findById(int id);
    std::optional<User> findByUsername(const QString& username);
    QVector<User> findAll();

    bool insert(User& user);          // sets user.id on success
    bool update(const User& user);
    bool remove(int id);

    bool usernameExists(const QString& username);

private:
    User rowToUser(const class QSqlQuery& query) const;
    QSqlDatabase& m_db;
};
