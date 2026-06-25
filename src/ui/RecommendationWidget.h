#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QTableView>
#include <QStandardItemModel>
#include <QLabel>
#include <QListWidget>

class QPushButton;

class RecommendationWidget : public QWidget {
    Q_OBJECT
public:
    explicit RecommendationWidget(QWidget* parent = nullptr);

private slots:
    void onCollegeNameEntered();
    void onMajorPicked(int row);
    void addVolunteer();
    void moveUp();
    void moveDown();
    void deleteSelected();
    void exportPdf();

private:
    void setupUi();

    // Input area
    QLineEdit* m_addInput = nullptr;
    QTableView* m_majorPicker = nullptr;
    QStandardItemModel* m_pickerModel = nullptr;
    QPushButton* m_addBtn = nullptr;
    int m_latestCollegeYear = 0;

    // Draft list
    QTableView* m_draftTable = nullptr;
    QStandardItemModel* m_draftModel = nullptr;
    QLabel* m_countLabel = nullptr;

    QPushButton* m_upBtn = nullptr;
    QPushButton* m_downBtn = nullptr;
    QPushButton* m_delBtn = nullptr;
    QPushButton* m_exportBtn = nullptr;
};
