#include "app/Application.h"

#include <QDebug>

Application& Application::instance() {
    static Application app;
    return app;
}

Application::~Application() {
    shutdown();
}

bool Application::initialize(const QString& dbPath) {
    if (!Database::instance().initialize(dbPath)) {
        qCritical() << "Failed to initialize database";
        return false;
    }

    m_authService = std::make_unique<AuthService>(Database::instance().connection());

    // Ensure admin user exists
    auto admin = m_authService->login("admin", "admin");
    if (!admin.has_value()) {
        auto created = m_authService->registerUser("admin", "admin", "系统管理员", "admin");
        if (created.has_value()) {
            qInfo() << "Default admin user created (admin/admin)";
        }
    }

    emit databaseReady();
    return true;
}

void Application::shutdown() {
    m_currentUser.reset();
    m_authService.reset();
    Database::instance().close();
}

QSqlDatabase& Application::database() {
    return Database::instance().connection();
}

void Application::setCurrentUser(std::optional<User> user) {
    m_currentUser = std::move(user);
    if (m_currentUser.has_value()) {
        emit userLoggedIn(*m_currentUser);
    } else {
        emit userLoggedOut();
    }
}
