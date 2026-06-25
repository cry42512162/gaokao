#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QComboBox>
#include <QTableView>
#include <QStandardItemModel>

class ReportDialog : public QDialog {
    Q_OBJECT
public:
    explicit ReportDialog(QWidget* parent = nullptr);

private slots:
    void addCollegeToReport();
    void generateReport();

private:
    void setupUi();

    QLineEdit* m_collegeInput = nullptr;
    QTableView* m_collegeTable = nullptr;
    QStandardItemModel* m_collegeModel = nullptr;
    QComboBox* m_reportType = nullptr;
    QComboBox* m_yearCombo = nullptr;
    QLineEdit* m_outputPath = nullptr;
};
