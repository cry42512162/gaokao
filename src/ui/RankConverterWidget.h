#pragma once

#include <QWidget>
#include <QSpinBox>
#include <QComboBox>
#include <QTableWidget>
#include <QLabel>

class QPushButton;

class RankConverterWidget : public QWidget {
    Q_OBJECT
public:
    explicit RankConverterWidget(QWidget* parent = nullptr);

private slots:
    void convertScoreToRank();
    void convertRankToScore();
    void importPdf();

private:
    void setupUi();
    bool parseAndImport(const QString& text, int year, const QString& province,
                        const QString& subjectGroup);
    bool checkScoreInRange(int score, int year, const QString& subject);

    // Score → Rank
    QSpinBox* m_scoreInput = nullptr;
    QComboBox* m_scoreYearCombo = nullptr;
    QComboBox* m_scoreSubjectCombo = nullptr;
    QLabel* m_scoreResultLabel = nullptr;

    // Rank → Score
    QSpinBox* m_rankInput = nullptr;
    QComboBox* m_rankYearCombo = nullptr;
    QComboBox* m_rankSubjectCombo = nullptr;
    QLabel* m_rankResultLabel = nullptr;

    // Cross-year conversion
    QSpinBox* m_crossScoreInput = nullptr;
    QComboBox* m_crossFromYear = nullptr;
    QComboBox* m_crossToYear = nullptr;
    QComboBox* m_crossSubject = nullptr;
    QTableWidget* m_crossResultTable = nullptr;

    // PDF import
    QPushButton* m_importBtn = nullptr;
    QLabel* m_importStatus = nullptr;
};
