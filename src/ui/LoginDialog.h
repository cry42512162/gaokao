#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr);

signals:
    void loginSuccess(int userId, const QString& username, const QString& role);

private slots:
    void onLogin();
    void onRegister();
    void switchToRegister();
    void switchToLogin();

private:
    void setupUi();
    void setupStyle();

    // Login page
    QWidget* m_loginPage = nullptr;
    QLineEdit* m_loginUsername = nullptr;
    QLineEdit* m_loginPassword = nullptr;
    QPushButton* m_loginBtn = nullptr;
    QPushButton* m_toRegisterBtn = nullptr;
    QLabel* m_loginError = nullptr;

    // Register page
    QWidget* m_registerPage = nullptr;
    QLineEdit* m_regUsername = nullptr;
    QLineEdit* m_regPassword = nullptr;
    QLineEdit* m_regConfirm = nullptr;
    QLineEdit* m_regDisplayName = nullptr;
    QPushButton* m_registerBtn = nullptr;
    QPushButton* m_toLoginBtn = nullptr;
    QLabel* m_regError = nullptr;

    QStackedWidget* m_stack = nullptr;
};
