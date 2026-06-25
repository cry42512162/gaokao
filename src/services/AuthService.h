#pragma once

#include "models/User.h"
#include <QSqlDatabase>
#include <optional>

class AuthService {
public:
    explicit AuthService(QSqlDatabase& db);

    /// Attempt login. Returns User on success, nullopt on failure.
    std::optional<User> login(const QString& username, const QString& password);

    /// Register a new user. Returns User on success, nullopt with error message.
    /// Error messages are set in `errorMessage`.
    std::optional<User> registerUser(const QString& username,
                                      const QString& password,
                                      const QString& displayName = {},
                                      const QString& role = "user");

    /// Change password for an existing user
    bool changePassword(int userId, const QString& oldPassword, const QString& newPassword);

    /// Get last error message
    QString lastError() const { return m_lastError; }

    /// List all users (admin only)
    QVector<User> listUsers();

    /// Delete a user (admin only)
    bool deleteUser(int userId);

private:
    QString hashPassword(const QString& password, const QString& salt) const;
    QString generateSalt() const;

    QSqlDatabase& m_db;
    QString m_lastError;
};
