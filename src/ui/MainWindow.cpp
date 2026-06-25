#include "ui/MainWindow.h"
#include "ui/DashboardWidget.h"
#include "ui/CollegeQueryWidget.h"
#include "ui/ComparisonWidget.h"
#include "ui/RankConverterWidget.h"
#include "ui/RecommendationWidget.h"
#include "ui/DataImportDialog.h"
#include "ui/ReportDialog.h"
#include "ui/UserManagerWidget.h"
#include "ui/LoginDialog.h"
#include "app/Application.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QApplication>
#include <QCloseEvent>
#include <QTimer>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUi();
    setupMenuBar();
    setupStatusBar();

    resize(Constants::WINDOW_WIDTH, Constants::WINDOW_HEIGHT);
    setWindowTitle(Constants::APP_NAME);
}

void MainWindow::setupUi() {
    // Central widget
    auto* centralWidget = new QWidget;
    auto* mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ─── Left sidebar ────────────────────────────────────────
    m_navList = new QListWidget;
    m_navList->setFixedWidth(Constants::SIDEBAR_WIDTH);
    m_navList->setSpacing(4);
    m_navList->setIconSize(QSize(Constants::NAV_ICON_SIZE, Constants::NAV_ICON_SIZE));

    createNavItem("📊", "首页仪表盘", 0);
    createNavItem("🔍", "院校查询", 1);
    createNavItem("📈", "多校对比", 2);
    createNavItem("🔄", "位次换算", 3);
    createNavItem("📝", "规划草稿", 4);
    createNavItem("📥", "数据导入", 5);
    createNavItem("📄", "报告生成", 6);
    createNavItem("👤", "用户管理", 7);

    m_navList->setStyleSheet(R"(
        QListWidget {
            background-color: #2c3e50;
            border: none;
            outline: none;
            padding: 8px 4px;
        }
        QListWidget::item {
            color: #bdc3c7;
            padding: 10px 12px;
            border-radius: 6px;
            margin: 2px 6px;
            font-size: 14px;
        }
        QListWidget::item:selected {
            background-color: #3377cc;
            color: white;
        }
        QListWidget::item:hover:!selected {
            background-color: #34495e;
            color: white;
        }
    )");

    mainLayout->addWidget(m_navList);

    // ─── Content area ────────────────────────────────────────
    m_contentStack = new QStackedWidget;
    m_contentStack->setStyleSheet("background-color: #f8f9fa;");

    m_dashboardWidget = new DashboardWidget;
    m_collegeQueryWidget = new CollegeQueryWidget;
    m_comparisonWidget = new ComparisonWidget;
    m_rankConverterWidget = new RankConverterWidget;
    m_recommendationWidget = new RecommendationWidget;
    m_userManagerWidget = new UserManagerWidget;

    // Placeholder pages for import and report (trigger dialogs)
    auto* importPlaceholder = new QWidget;
    auto* reportPlaceholder = new QWidget;

    m_contentStack->addWidget(m_dashboardWidget);          // 0
    m_contentStack->addWidget(m_collegeQueryWidget);       // 1
    m_contentStack->addWidget(m_comparisonWidget);         // 2
    m_contentStack->addWidget(m_rankConverterWidget);      // 3
    m_contentStack->addWidget(m_recommendationWidget);     // 4
    m_contentStack->addWidget(importPlaceholder);          // 5
    m_contentStack->addWidget(reportPlaceholder);          // 6
    m_contentStack->addWidget(m_userManagerWidget);        // 7

    mainLayout->addWidget(m_contentStack, 1);
    setCentralWidget(centralWidget);

    // ─── Navigation connection ───────────────────────────────
    connect(m_navList, &QListWidget::currentRowChanged,
            this, &MainWindow::onNavItemChanged);

    // Select dashboard by default
    m_navList->setCurrentRow(0);
}

void MainWindow::createNavItem(const QString& icon, const QString& text, int index) {
    auto* item = new QListWidgetItem(QString("%1  %2").arg(icon, text));
    item->setData(Qt::UserRole, index);
    m_navList->addItem(item);
}

void MainWindow::setupMenuBar() {
    // File menu
    auto* fileMenu = menuBar()->addMenu("文件(&F)");
    fileMenu->addAction("导入数据...", this, &MainWindow::onImportData, QKeySequence("Ctrl+I"));
    fileMenu->addAction("导出报告...", this, &MainWindow::onGenerateReport, QKeySequence("Ctrl+R"));
    fileMenu->addSeparator();
    fileMenu->addAction("退出(&X)", this, []() { qApp->quit(); }, QKeySequence("Alt+F4"));

    // Account menu
    auto* accountMenu = menuBar()->addMenu("账户(&A)");
    accountMenu->addAction("切换用户/退出登录", this, &MainWindow::onLogout);

    // Help menu
    auto* helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("关于...", this, [this]() {
        QMessageBox::about(this, "关于",
            QString("<h3>%1 v%2</h3>"
                    "<p>帮助高考志愿规划师高效分析录取数据。</p>"
                    "<p>支持数据导入、院校对比、位次换算、智能推荐等功能。</p>"
                    "<hr>"
                    "<p>程序作者：陈彦榕</p>"
                    "<p>有疑问请发邮件到 "
                    "<a href='mailto:cry20061025@qq.com'>cry20061025@qq.com</a></p>")
            .arg(Constants::APP_NAME, Constants::APP_VERSION));
    });
}

void MainWindow::setupStatusBar() {
    m_statusUser = new QLabel;
    m_statusDataRange = new QLabel;
    m_statusProvince = new QLabel("广东");

    statusBar()->addWidget(m_statusUser);
    statusBar()->addPermanentWidget(m_statusProvince);
    statusBar()->addPermanentWidget(m_statusDataRange);

    statusBar()->setStyleSheet("QStatusBar { background: #ecf0f1; border-top: 1px solid #ddd; }");
}

void MainWindow::setUserInfo(const QString& username, const QString& role) {
    QString roleText = (role == "admin") ? "管理员" : "用户";
    m_statusUser->setText(QString("  当前用户: %1 (%2)  ").arg(username, roleText));
    m_userManagerWidget->setEnabled(role == "admin");

    // Hide user management from nav if not admin
    // (could also dynamically remove the nav item)

    refreshDashboard();
}

void MainWindow::refreshDashboard() {
    CollegeDao collegeDao(Application::instance().database());
    AdmissionDao admissionDao(Application::instance().database());

    int collegeCount = collegeDao.count();
    int minYr = admissionDao.minYear();
    int maxYr = admissionDao.maxYear();

    m_statusDataRange->setText(
        QString("数据范围: %1 - %2  |  收录院校: %3 所  ")
            .arg(minYr > 0 ? QString::number(minYr) : "—")
            .arg(maxYr > 0 ? QString::number(maxYr) : "—")
            .arg(collegeCount)
    );

    m_dashboardWidget->refresh(collegeCount, minYr, maxYr);
}

void MainWindow::onNavItemChanged(int index) {
    if (index < 0 || index >= m_contentStack->count())
        return;

    // Pages 5 (import) and 6 (report) trigger dialogs, then switch back
    if (index == 5) {
        onImportData();
        // Reset to dashboard after dialog
        QTimer::singleShot(100, this, [this]() {
            m_navList->blockSignals(true);
            m_navList->setCurrentRow(0);
            m_navList->blockSignals(false);
        });
        return;
    }
    if (index == 6) {
        onGenerateReport();
        QTimer::singleShot(100, this, [this]() {
            m_navList->blockSignals(true);
            m_navList->setCurrentRow(0);
            m_navList->blockSignals(false);
        });
        return;
    }

    m_contentStack->setCurrentIndex(index);
}

void MainWindow::onImportData() {
    DataImportDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshDashboard();
    }
}

void MainWindow::onGenerateReport() {
    ReportDialog dialog(this);
    dialog.exec();
}

void MainWindow::onLogout() {
    auto reply = QMessageBox::question(this, "退出登录",
        "确定要退出登录吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        Application::instance().setCurrentUser(std::nullopt);
        close();

        // Show login dialog again
        LoginDialog login;
        if (login.exec() == QDialog::Accepted) {
            MainWindow* newWin = new MainWindow;
            const User* user = Application::instance().currentUser();
            if (user) {
                newWin->setUserInfo(user->username, user->role);
            }
            newWin->show();
        } else {
            qApp->quit();
        }
    }
}

void MainWindow::onUserManager() {
    m_navList->setCurrentRow(7);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    QMainWindow::closeEvent(event);
}
