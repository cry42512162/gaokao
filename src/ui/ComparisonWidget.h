#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QListWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QScrollBar>
#include <QVector>

class QChartView;
class QCheckBox;

class ComparisonWidget : public QWidget {
    Q_OBJECT
public:
    explicit ComparisonWidget(QWidget* parent = nullptr);

private slots:
    void onCollegeNameEntered();
    void onMajorPicked(int row);
    void addCollege();
    void removeSelected();
    void runComparison();
    void applySubjectFilter();

private:
    void setupUi();

    // Input area
    QLineEdit* m_addInput = nullptr;
    QLineEdit* m_codeInput = nullptr;
    QLineEdit* m_majorInput = nullptr;
    QListWidget* m_selectedList = nullptr;
    QTableView* m_majorPicker = nullptr;
    QStandardItemModel* m_pickerModel = nullptr;
    QCheckBox* m_subjectFilter = nullptr;

    // Comparison result
    QTableView* m_frozenTable = nullptr;
    QStandardItemModel* m_frozenModel = nullptr;
    QTableView* m_yearTable = nullptr;
    QStandardItemModel* m_yearModel = nullptr;
    QVector<int> m_pivotYears;
    QChartView* m_chartView = nullptr;
};
