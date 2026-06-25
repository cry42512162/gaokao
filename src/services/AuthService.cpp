#include "services/AuthService.h"
#include "db/UserDao.h"

#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QDebug>

AuthService::AuthService(QSqlDatabase& db) : m_db(db) {}

std::optional<User> AuthService::login(const QString& username, const QString& password) {
    UserDao dao(m_db);
    auto userOpt = dao.findByUsername(username);

    if (!userOpt.has_value()) {
        m_lastError = "用户名不存在";
        return std::nullopt;
    }

    const User& user = userOpt.value();
    QString hashed = hashPassword(password, user.salt);

    if (hashed != user.passwordHash) {
        m_lastError = "密码错误";
        return std::nullopt;
    }

    return user;
}

std::optional<User> AuthService::registerUser(const QString& username,
                                               const QString& password,
                                               const QString& displayName,
                                               const QString& role) {
    UserDao dao(m_db);

    // Validate
    if (username.trimmed().isEmpty()) {
        m_lastError = "用户名不能为空";
        return std::nullopt;
    }
    if (password.length() < 4) {
        m_lastError = "密码至少需要4位";
        return std::nullopt;
    }
    if (dao.usernameExists(username)) {
        m_lastError = "用户名已存在";
        return std::nullopt;
    }

    User user;
    user.username = username.trimmed();
    user.displayName = displayName.isEmpty() ? user.username : displayName;
    user.role = role;
    user.salt = generateSalt();
    user.passwordHash = hashPassword(password, user.salt);

    if (!dao.insert(user)) {
        m_lastError = "注册失败，请重试";
        return std::nullopt;
    }

    m_lastError.clear();
    return user;
}

bool AuthService::changePassword(int userId, const QString& oldPassword,
                                  const QString& newPassword) {
    UserDao dao(m_db);
    auto userOpt = dao.findById(userId);

    if (!userOpt.has_value()) {
        m_lastError = "用户不存在";
        return false;
    }

    User user = userOpt.value();
    if (hashPassword(oldPassword, user.salt) != user.passwordHash) {
        m_lastError = "原密码错误";
        return false;
    }

    if (newPassword.length() < 4) {
        m_lastError = "新密码至少需要4位";
        return false;
    }

    user.passwordHash = hashPassword(newPassword, user.salt);
    if (!dao.update(user)) {
        m_lastError = "密码修改失败";
        return false;
    }

    return true;
}

QVector<User> AuthService::listUsers() {
    UserDao dao(m_db);
    return dao.findAll();
}

bool AuthService::deleteUser(int userId) {
    UserDao dao(m_db);
    if (!dao.remove(userId)) {
        m_lastError = "删除用户失败";
        return false;
    }
    return true;
}

QString AuthService::hashPassword(const QString& password, const QString& salt) const {
    QByteArray data = (password + salt).toUtf8();
    return QString::fromLatin1(
        QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex()
    );
}

QString AuthService::generateSalt() const {
    QByteArray salt;
    salt.resize(16);
    for (int i = 0; i < 16; ++i) {
        salt[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
    return QString::fromLatin1(salt.toHex());
}
