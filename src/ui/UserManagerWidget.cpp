#include "ui/UserManagerWidget.h"
#include "app/Application.h"
#include "services/AuthService.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QInputDialog>
#include <QMessageBox>
#include <QHeaderView>

UserManagerWidget::UserManagerWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
    refreshUserList();
}

void UserManagerWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 20, 30, 20);
    mainLayout->setSpacing(16);

    auto* title = new QLabel("用户管理");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(title);

    auto* desc = new QLabel("管理系统用户账号。此功能仅限管理员使用。");
    desc->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    mainLayout->addWidget(desc);

    // ─── Toolbar ──────────────────────────────────────────────
    auto* toolbar = new QHBoxLayout;
    m_addBtn = new QPushButton("添加用户");
    m_addBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                            "padding: 8px 16px; border-radius: 4px; }");
    m_deleteBtn = new QPushButton("删除选中");
    m_deleteBtn->setStyleSheet("QPushButton { background: #e74c3c; color: white; "
                               "padding: 8px 16px; border-radius: 4px; }");
    m_refreshBtn = new QPushButton("刷新");
    toolbar->addWidget(m_addBtn);
    toolbar->addWidget(m_deleteBtn);
    toolbar->addWidget(m_refreshBtn);
    toolbar->addStretch();
    mainLayout->addLayout(toolbar);

    // ─── User table ───────────────────────────────────────────
    m_userModel = new QStandardItemModel;
    m_userModel->setHorizontalHeaderLabels(
        {"ID", "用户名", "显示名", "角色", "创建时间"});
    m_userTable = new QTableView;
    m_userTable->setModel(m_userModel);
    m_userTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_userTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_userTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_userTable->verticalHeader()->setVisible(false);
    m_userTable->setColumnHidden(0, true);
    m_userTable->horizontalHeader()->setStretchLastSection(true);
    m_userTable->setStyleSheet("QTableView { border: 1px solid #ddd; gridline-color: #eee; "
                               "selection-background-color: #d0e1fd; }");
    mainLayout->addWidget(m_userTable);

    // ─── Connections ─────────────────────────────────────────
    connect(m_addBtn, &QPushButton::clicked, this, &UserManagerWidget::onAddUser);
    connect(m_deleteBtn, &QPushButton::clicked, this, &UserManagerWidget::onDeleteUser);
    connect(m_refreshBtn, &QPushButton::clicked, this, &UserManagerWidget::refreshUserList);
}

void UserManagerWidget::refreshUserList() {
    AuthService auth(Application::instance().database());
    auto users = auth.listUsers();

    m_userModel->removeRows(0, m_userModel->rowCount());
    for (const auto& u : users) {
        QList<QStandardItem*> row;
        row << new QStandardItem(QString::number(u.id))
            << new QStandardItem(u.username)
            << new QStandardItem(u.displayName)
            << new QStandardItem(u.isAdmin() ? "管理员" : "普通用户")
            << new QStandardItem(u.createdAt.toString("yyyy-MM-dd hh:mm"));
        m_userModel->appendRow(row);
    }
}

void UserManagerWidget::onAddUser() {
    bool ok;
    QString username = QInputDialog::getText(this, "添加用户",
        "请输入用户名:", QLineEdit::Normal, "", &ok);
    if (!ok || username.isEmpty()) return;

    QString password = QInputDialog::getText(this, "添加用户",
        "请输入密码 (至少4位):", QLineEdit::Password, "", &ok);
    if (!ok || password.isEmpty()) return;

    QString displayName = QInputDialog::getText(this, "添加用户",
        "显示名称 (可选):", QLineEdit::Normal, "", &ok);

    AuthService auth(Application::instance().database());
    auto user = auth.registerUser(username, password, displayName);

    if (user.has_value()) {
        refreshUserList();
    } else {
        QMessageBox::warning(this, "错误", auth.lastError());
    }
}

void UserManagerWidget::onDeleteUser() {
    auto selection = m_userTable->selectionModel()->selectedRows();
    if (selection.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先选择要删除的用户");
        return;
    }

    int row = selection.first().row();
    int userId = m_userModel->item(row, 0)->text().toInt();
    QString username = m_userModel->item(row, 1)->text();

    if (userId == Application::instance().currentUserId()) {
        QMessageBox::warning(this, "提示", "不能删除当前登录的用户");
        return;
    }

    auto reply = QMessageBox::question(this, "确认删除",
        QString("确定要删除用户「%1」吗？此操作不可逆。").arg(username),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        AuthService auth(Application::instance().database());
        if (auth.deleteUser(userId)) {
            refreshUserList();
        } else {
            QMessageBox::critical(this, "错误", auth.lastError());
        }
    }
}
