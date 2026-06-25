#pragma once

#include <QMainWindow>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>

class DashboardWidget;
class CollegeQueryWidget;
class ComparisonWidget;
class RankConverterWidget;
class RecommendationWidget;
class DataImportDialog;
class ReportDialog;
class UserManagerWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    void setUserInfo(const QString& username, const QString& role);
    void refreshDashboard();

private slots:
    void onNavItemChanged(int index);
    void onImportData();
    void onGenerateReport();
    void onLogout();
    void onUserManager();

private:
    void setupUi();
    void setupMenuBar();
    void setupStatusBar();
    void createNavItem(const QString& icon, const QString& text, int index);
    void closeEvent(QCloseEvent* event) override;

    // Navigation
    QListWidget* m_navList = nullptr;
    QStackedWidget* m_contentStack = nullptr;

    // Pages
    DashboardWidget* m_dashboardWidget = nullptr;
    CollegeQueryWidget* m_collegeQueryWidget = nullptr;
    ComparisonWidget* m_comparisonWidget = nullptr;
    RankConverterWidget* m_rankConverterWidget = nullptr;
    RecommendationWidget* m_recommendationWidget = nullptr;
    UserManagerWidget* m_userManagerWidget = nullptr;

    // Status bar labels
    QLabel* m_statusUser = nullptr;
    QLabel* m_statusDataRange = nullptr;
    QLabel* m_statusProvince = nullptr;
};
