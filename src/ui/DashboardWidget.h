#pragma once

#include <QWidget>
#include <QLabel>

class DashboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget* parent = nullptr);
    void refresh(int collegeCount, int minYear, int maxYear);

signals:
    void quickSearchRequested(const QString& keyword);

private:
    void setupUi();

    QLabel* m_collegeCountLabel = nullptr;
    QLabel* m_yearRangeLabel = nullptr;
    QLabel* m_welcomeLabel = nullptr;
};
