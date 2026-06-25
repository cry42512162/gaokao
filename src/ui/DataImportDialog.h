#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QProgressBar>

class DataImportDialog : public QDialog {
    Q_OBJECT
public:
    explicit DataImportDialog(QWidget* parent = nullptr);

private slots:
    void browseFile();
    void runImport();
    void onFileChanged(const QString& path);

private:
    void setupUi();
    int autoDetectYear(const QString& pdfPath);

    QLineEdit* m_filePath = nullptr;
    QComboBox* m_importType = nullptr;  // 录取数据/一分一段表
    QComboBox* m_yearCombo = nullptr;
    QComboBox* m_subjectCombo = nullptr;
    QTextEdit* m_previewLog = nullptr;
    QProgressBar* m_progress = nullptr;
};
