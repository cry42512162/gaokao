#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QTableView>
#include <QLabel>
#include <QStandardItemModel>
#include <QScrollBar>
#include <QVector>

class QChartView;
class QChart;

class QCheckBox;

class CollegeQueryWidget : public QWidget {
    Q_OBJECT
public:
    explicit CollegeQueryWidget(QWidget* parent = nullptr);

public slots:
    void searchCollege(const QString& keyword = {});

private:
    void setupUi();
    void showCollegeDetail(int collegeId);
    void applySubjectFilter();

    // Filters
    QCheckBox* m_subjectFilter = nullptr;

    // Search
    QLineEdit* m_searchInput = nullptr;
    QComboBox* m_locationFilter = nullptr;
    QComboBox* m_typeFilter = nullptr;
    QTableView* m_resultTable = nullptr;
    QStandardItemModel* m_resultModel = nullptr;

    // Detail panel
    QWidget* m_detailPanel = nullptr;
    QLabel* m_detailName = nullptr;
    QLabel* m_detailInfo = nullptr;

    // Frozen column table (专业组代码, 专业名称, 选科)
    QTableView* m_frozenTable = nullptr;
    QStandardItemModel* m_frozenModel = nullptr;

    // Year columns table (scrollable)
    QTableView* m_yearTable = nullptr;
    QStandardItemModel* m_yearModel = nullptr;
    QVector<int> m_pivotYears;  // years displayed as columns (desc)

    QChartView* m_chartView = nullptr;
};
