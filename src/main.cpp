#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include <QStandardPaths>
#include <QListWidget>
#include <QStackedWidget>

#include "app/Application.h"
#include "db/UserDao.h"
#include "models/User.h"
#include "ui/LoginDialog.h"
#include "ui/SubjectDialog.h"
#include "ui/MainWindow.h"
#include "ui/DashboardWidget.h"
#include "ui/CollegeQueryWidget.h"
#include "utils/Constants.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(Constants::APP_NAME);
    app.setApplicationVersion(Constants::APP_VERSION);
    app.setOrganizationName(Constants::ORG_NAME);

    // Global application style
    app.setStyleSheet(R"(
        QMainWindow {
            background-color: #f8f9fa;
        }
        QMenuBar {
            background-color: #2c3e50;
            color: #ecf0f1;
            padding: 2px;
        }
        QMenuBar::item:selected {
            background-color: #3377cc;
        }
        QMenu {
            background-color: white;
            border: 1px solid #ddd;
        }
        QMenu::item:selected {
            background-color: #3377cc;
            color: white;
        }
        QStatusBar {
            background-color: #ecf0f1;
            color: #7f8c8d;
            font-size: 12px;
        }
    )");

    // ─── Database initialization ─────────────────────────────
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString dbPath = dataDir + "/" + Constants::DB_FILENAME;

    if (!Application::instance().initialize(dbPath)) {
        QMessageBox::critical(nullptr, "错误",
            "数据库初始化失败，程序无法启动。\n路径: " + dbPath);
        return 1;
    }

    // ─── Login loop ──────────────────────────────────────────
    LoginDialog loginDialog;
    if (loginDialog.exec() != QDialog::Accepted) {
        return 0;  // User cancelled login
    }

    // ─── Subject selection (first login or no subjects set) ──
    const User* currentUser = Application::instance().currentUser();
    if (!currentUser) {
        return 1;
    }

    if (currentUser->primarySubject.isEmpty()) {
        SubjectDialog subjDialog;
        if (subjDialog.exec() == QDialog::Accepted) {
            User u = *currentUser;
            u.primarySubject = subjDialog.primarySubject();
            u.secondarySubject1 = subjDialog.secondarySubject1();
            u.secondarySubject2 = subjDialog.secondarySubject2();
            Application::instance().setCurrentUser(u);

            UserDao dao(Application::instance().database());
            dao.update(u);
        }
    }

    MainWindow mainWindow;
    mainWindow.setUserInfo(currentUser->username, currentUser->role);

    // Connect quick search from dashboard to college query page
    auto* dashboard = mainWindow.findChild<DashboardWidget*>();
    if (dashboard) {
        QObject::connect(dashboard, &DashboardWidget::quickSearchRequested,
                         [&](const QString& keyword) {
            // Switch to college query page and trigger search
            auto* navList = mainWindow.findChild<QListWidget*>();
            auto* stack = mainWindow.findChild<QStackedWidget*>();
            if (navList && stack) {
                navList->setCurrentRow(1); // College query page
                auto* queryWidget = qobject_cast<CollegeQueryWidget*>(
                    stack->widget(1));
                if (queryWidget) {
                    queryWidget->searchCollege(keyword);
                }
            }
        });
    }

    mainWindow.show();

    int result = app.exec();

    Application::instance().shutdown();
    return result;
}
