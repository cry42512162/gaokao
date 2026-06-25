#pragma once

#include "models/User.h"
#include "db/Database.h"
#include "services/AuthService.h"

#include <QObject>
#include <memory>

/// Application-wide singleton holding global state
class Application : public QObject {
    Q_OBJECT
public:
    static Application& instance();

    bool initialize(const QString& dbPath);
    void shutdown();

    // Accessors
    QSqlDatabase& database();
    AuthService* authService() { return m_authService.get(); }

    const User* currentUser() const {
        return m_currentUser.has_value() ? &*m_currentUser : nullptr;
    }
    void setCurrentUser(std::optional<User> user);
    bool isLoggedIn() const { return m_currentUser.has_value(); }
    int currentUserId() const { return m_currentUser ? m_currentUser->id : -1; }

signals:
    void userLoggedIn(const User& user);
    void userLoggedOut();
    void databaseReady();

private:
    Application() = default;
    ~Application() override;

    std::unique_ptr<AuthService> m_authService;
    std::optional<User> m_currentUser;
};
