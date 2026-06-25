#include "ui/LoginDialog.h"
#include "app/Application.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QApplication>
#include <QStyle>

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUi();
    setupStyle();
    setWindowTitle(QString("%1 - 登录").arg(Constants::APP_NAME));
    setFixedSize(420, 380);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
}

void LoginDialog::setupUi() {
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(30, 30, 30, 30);

    // Title
    auto* titleLabel = new QLabel("🎓 高考志愿规划师助手");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; margin-bottom: 10px;");
    outerLayout->addWidget(titleLabel);

    auto* subtitleLabel = new QLabel("请登录以继续");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("color: #888; margin-bottom: 20px;");
    outerLayout->addWidget(subtitleLabel);

    // Stacked widget for login/register pages
    m_stack = new QStackedWidget;
    outerLayout->addWidget(m_stack);

    // ─── Login Page ──────────────────────────────────────────
    m_loginPage = new QWidget;
    auto* loginLayout = new QVBoxLayout(m_loginPage);
    loginLayout->setContentsMargins(0, 0, 0, 0);

    auto* loginForm = new QFormLayout;
    m_loginUsername = new QLineEdit;
    m_loginUsername->setPlaceholderText("请输入用户名");
    m_loginPassword = new QLineEdit;
    m_loginPassword->setPlaceholderText("请输入密码");
    m_loginPassword->setEchoMode(QLineEdit::Password);
    loginForm->addRow("用户名:", m_loginUsername);
    loginForm->addRow("密  码:", m_loginPassword);
    loginLayout->addLayout(loginForm);

    m_loginError = new QLabel;
    m_loginError->setStyleSheet("color: red; font-size: 12px;");
    m_loginError->setVisible(false);
    loginLayout->addWidget(m_loginError);

    m_loginBtn = new QPushButton("登 录");
    m_loginBtn->setDefault(true);
    loginLayout->addWidget(m_loginBtn);

    m_toRegisterBtn = new QPushButton("还没有账号？点击注册");
    m_toRegisterBtn->setFlat(true);
    m_toRegisterBtn->setStyleSheet("color: #3377cc; border: none;");
    loginLayout->addWidget(m_toRegisterBtn);

    m_stack->addWidget(m_loginPage);

    // ─── Register Page ───────────────────────────────────────
    m_registerPage = new QWidget;
    auto* regLayout = new QVBoxLayout(m_registerPage);
    regLayout->setContentsMargins(0, 0, 0, 0);

    auto* regForm = new QFormLayout;
    m_regUsername = new QLineEdit;
    m_regUsername->setPlaceholderText("请输入用户名");
    m_regDisplayName = new QLineEdit;
    m_regDisplayName->setPlaceholderText("显示名称（可选）");
    m_regPassword = new QLineEdit;
    m_regPassword->setPlaceholderText("请输入密码（至少4位）");
    m_regPassword->setEchoMode(QLineEdit::Password);
    m_regConfirm = new QLineEdit;
    m_regConfirm->setPlaceholderText("请再次输入密码");
    m_regConfirm->setEchoMode(QLineEdit::Password);

    regForm->addRow("用户名:", m_regUsername);
    regForm->addRow("显示名:", m_regDisplayName);
    regForm->addRow("密  码:", m_regPassword);
    regForm->addRow("确  认:", m_regConfirm);
    regLayout->addLayout(regForm);

    m_regError = new QLabel;
    m_regError->setStyleSheet("color: red; font-size: 12px;");
    m_regError->setVisible(false);
    regLayout->addWidget(m_regError);

    m_registerBtn = new QPushButton("注 册");
    regLayout->addWidget(m_registerBtn);

    m_toLoginBtn = new QPushButton("已有账号？返回登录");
    m_toLoginBtn->setFlat(true);
    m_toLoginBtn->setStyleSheet("color: #3377cc; border: none;");
    regLayout->addWidget(m_toLoginBtn);

    m_stack->addWidget(m_registerPage);

    // ─── Connections ─────────────────────────────────────────
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLogin);
    connect(m_registerBtn, &QPushButton::clicked, this, &LoginDialog::onRegister);
    connect(m_toRegisterBtn, &QPushButton::clicked, this, &LoginDialog::switchToRegister);
    connect(m_toLoginBtn, &QPushButton::clicked, this, &LoginDialog::switchToLogin);

    // Enter key in password fields triggers action
    connect(m_loginPassword, &QLineEdit::returnPressed, this, &LoginDialog::onLogin);
    connect(m_regConfirm, &QLineEdit::returnPressed, this, &LoginDialog::onRegister);
}

void LoginDialog::setupStyle() {
    setStyleSheet(R"(
        QDialog {
            background-color: #f5f6fa;
        }
        QLineEdit {
            padding: 8px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
        }
        QLineEdit:focus {
            border-color: #3377cc;
        }
        QPushButton {
            padding: 10px;
            border: none;
            border-radius: 4px;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton#loginBtn, QPushButton#registerBtn {
            background-color: #3377cc;
            color: white;
        }
        QPushButton#loginBtn:hover, QPushButton#registerBtn:hover {
            background-color: #2868b0;
        }
    )");
    m_loginBtn->setObjectName("loginBtn");
    m_registerBtn->setObjectName("registerBtn");
}

void LoginDialog::onLogin() {
    QString username = m_loginUsername->text().trimmed();
    QString password = m_loginPassword->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_loginError->setText("请输入用户名和密码");
        m_loginError->setVisible(true);
        return;
    }

    AuthService auth(Application::instance().database());
    auto user = auth.login(username, password);

    if (user.has_value()) {
        Application::instance().setCurrentUser(user);
        emit loginSuccess(user->id, user->username, user->role);
        accept();
    } else {
        m_loginError->setText(auth.lastError());
        m_loginError->setVisible(true);
    }
}

void LoginDialog::onRegister() {
    QString username = m_regUsername->text().trimmed();
    QString displayName = m_regDisplayName->text().trimmed();
    QString password = m_regPassword->text();
    QString confirm = m_regConfirm->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_regError->setText("用户名和密码不能为空");
        m_regError->setVisible(true);
        return;
    }
    if (password != confirm) {
        m_regError->setText("两次输入的密码不一致");
        m_regError->setVisible(true);
        return;
    }

    AuthService auth(Application::instance().database());
    auto user = auth.registerUser(username, password, displayName);

    if (user.has_value()) {
        Application::instance().setCurrentUser(user);
        emit loginSuccess(user->id, user->username, user->role);
        accept();
    } else {
        m_regError->setText(auth.lastError());
        m_regError->setVisible(true);
    }
}

void LoginDialog::switchToRegister() {
    m_loginError->setVisible(false);
    m_stack->setCurrentIndex(1);
}

void LoginDialog::switchToLogin() {
    m_regError->setVisible(false);
    m_stack->setCurrentIndex(0);
}
