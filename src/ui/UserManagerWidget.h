#pragma once

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>

class UserManagerWidget : public QWidget {
    Q_OBJECT
public:
    explicit UserManagerWidget(QWidget* parent = nullptr);

private slots:
    void refreshUserList();
    void onAddUser();
    void onDeleteUser();

private:
    void setupUi();

    QTableView* m_userTable = nullptr;
    QStandardItemModel* m_userModel = nullptr;
    QPushButton* m_addBtn = nullptr;
    QPushButton* m_deleteBtn = nullptr;
    QPushButton* m_refreshBtn = nullptr;
};
