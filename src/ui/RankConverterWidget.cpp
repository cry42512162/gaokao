#include "ui/RankConverterWidget.h"
#include "app/Application.h"
#include "services/RankConversionService.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QFileDialog>
#include <QProcess>
#include <QTemporaryFile>
#include <QMessageBox>
#include <QInputDialog>
#include <QSqlQuery>
#include <QSqlError>
#include <QRegularExpression>

RankConverterWidget::RankConverterWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void RankConverterWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 20, 30, 20);
    mainLayout->setSpacing(20);

    auto* title = new QLabel("位次换算");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(title);

    auto* desc = new QLabel("基于一分一段表，实现跨年份分数与位次的等价转换");
    desc->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    mainLayout->addWidget(desc);

    // ─── PDF import bar ─────────────────────────────────────
    auto* importRow = new QHBoxLayout;
    m_importBtn = new QPushButton("导入一分一段表PDF");
    m_importBtn->setStyleSheet("QPushButton { background: #e67e22; color: white; "
                               "padding: 8px 16px; border-radius: 4px; font-weight: bold; }");
    m_importStatus = new QLabel;
    m_importStatus->setStyleSheet("color: #888; font-size: 12px;");
    importRow->addWidget(m_importBtn);
    importRow->addWidget(m_importStatus, 1);
    mainLayout->addLayout(importRow);

    connect(m_importBtn, &QPushButton::clicked, this, &RankConverterWidget::importPdf);

    // ─── Row 1: Score → Rank ─────────────────────────────────
    auto* row1Layout = new QHBoxLayout;
    row1Layout->setSpacing(20);

    // Score → Rank
    auto* s2rGroup = new QGroupBox("分数 → 位次");
    auto* s2rLayout = new QFormLayout(s2rGroup);
    auto* s2rRow = new QHBoxLayout;
    m_scoreYearCombo = new QComboBox;
    for (int y = Constants::MAX_YEAR; y >= Constants::MIN_YEAR; --y)
        m_scoreYearCombo->addItem(QString::number(y));
    m_scoreSubjectCombo = new QComboBox;
    m_scoreSubjectCombo->addItems(Constants::subjectGroups());
    m_scoreInput = new QSpinBox;
    m_scoreInput->setRange(100, 750);
    m_scoreInput->setValue(600);
    auto* s2rBtn = new QPushButton("查询位次");
    s2rRow->addWidget(m_scoreInput);
    s2rRow->addWidget(new QLabel("分 |"));
    s2rRow->addWidget(m_scoreYearCombo);
    s2rRow->addWidget(m_scoreSubjectCombo);
    s2rRow->addWidget(s2rBtn);
    s2rLayout->addRow("输入:", s2rRow);
    m_scoreResultLabel = new QLabel("请输入分数查询对应位次");
    m_scoreResultLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #3377cc; "
                                       "padding: 10px;");
    s2rLayout->addRow("结果:", m_scoreResultLabel);
    row1Layout->addWidget(s2rGroup);

    // Rank → Score
    auto* r2sGroup = new QGroupBox("位次 → 分数");
    auto* r2sLayout = new QFormLayout(r2sGroup);
    auto* r2sRow = new QHBoxLayout;
    m_rankYearCombo = new QComboBox;
    for (int y = Constants::MAX_YEAR; y >= Constants::MIN_YEAR; --y)
        m_rankYearCombo->addItem(QString::number(y));
    m_rankSubjectCombo = new QComboBox;
    m_rankSubjectCombo->addItems(Constants::subjectGroups());
    m_rankInput = new QSpinBox;
    m_rankInput->setRange(1, 999999);
    m_rankInput->setValue(20000);
    auto* r2sBtn = new QPushButton("查询分数");
    r2sRow->addWidget(m_rankInput);
    r2sRow->addWidget(new QLabel("名 |"));
    r2sRow->addWidget(m_rankYearCombo);
    r2sRow->addWidget(m_rankSubjectCombo);
    r2sRow->addWidget(r2sBtn);
    r2sLayout->addRow("输入:", r2sRow);
    m_rankResultLabel = new QLabel("请输入位次查询对应分数");
    m_rankResultLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #27ae60; "
                                      "padding: 10px;");
    r2sLayout->addRow("结果:", m_rankResultLabel);
    row1Layout->addWidget(r2sGroup);

    mainLayout->addLayout(row1Layout);

    // ─── Row 2: Cross-year conversion ────────────────────────
    auto* crossGroup = new QGroupBox("跨年份分数转换");
    auto* crossLayout = new QVBoxLayout(crossGroup);

    auto* crossInputLayout = new QHBoxLayout;
    m_crossScoreInput = new QSpinBox;
    m_crossScoreInput->setRange(100, 750);
    m_crossScoreInput->setValue(600);
    m_crossFromYear = new QComboBox;
    m_crossToYear = new QComboBox;
    for (int y = Constants::MAX_YEAR; y >= Constants::MIN_YEAR; --y) {
        m_crossFromYear->addItem(QString::number(y));
        m_crossToYear->addItem(QString::number(y));
    }
    m_crossToYear->setCurrentIndex(1); // default to different year
    m_crossSubject = new QComboBox;
    m_crossSubject->addItems(Constants::subjectGroups());
    auto* crossBtn = new QPushButton("转换");
    crossBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                            "padding: 8px 20px; border-radius: 4px; font-weight: bold; }");

    crossInputLayout->addWidget(new QLabel("输入分数:"));
    crossInputLayout->addWidget(m_crossScoreInput);
    crossInputLayout->addWidget(new QLabel("分 |"));
    crossInputLayout->addWidget(new QLabel("从:"));
    crossInputLayout->addWidget(m_crossFromYear);
    crossInputLayout->addWidget(new QLabel("到:"));
    crossInputLayout->addWidget(m_crossToYear);
    crossInputLayout->addWidget(m_crossSubject);
    crossInputLayout->addWidget(crossBtn);
    crossInputLayout->addStretch();
    crossLayout->addLayout(crossInputLayout);

    m_crossResultTable = new QTableWidget;
    m_crossResultTable->setColumnCount(4);
    m_crossResultTable->setHorizontalHeaderLabels(
        {"源年份", "源分数", "对应位次", "目标年份等效分数"});
    m_crossResultTable->horizontalHeader()->setStretchLastSection(true);
    m_crossResultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_crossResultTable->setMaximumHeight(200);
    crossLayout->addWidget(m_crossResultTable);

    mainLayout->addWidget(crossGroup);
    mainLayout->addStretch();

    // ─── Connections ─────────────────────────────────────────
    connect(s2rBtn, &QPushButton::clicked, this, &RankConverterWidget::convertScoreToRank);
    connect(r2sBtn, &QPushButton::clicked, this, &RankConverterWidget::convertRankToScore);
    connect(crossBtn, &QPushButton::clicked, this, [this]() {
        convertScoreToRank();   // trigger cross-year display
    });
}

void RankConverterWidget::convertScoreToRank() {
    RankConversionService svc(Application::instance().database());
    int score = m_scoreInput->value();
    int year = m_scoreYearCombo->currentText().toInt();
    QString subject = m_scoreSubjectCombo->currentText();

    // Check score bounds for this year+subject
    if (!checkScoreInRange(score, year, subject))
        return;

    auto srOpt = svc.scoreToRank("广东", year, subject, score);
    if (srOpt.has_value()) {
        m_scoreResultLabel->setText(
            QString("%1年 %2 %3分 → 全省位次: %4名 (本段%5人)")
                .arg(year).arg(subject).arg(score)
                .arg(srOpt->cumulativeRank).arg(srOpt->segmentCount)
        );

        // Also show cross-year equivalence
        int toYear = m_crossToYear->currentText().toInt();
        int fromYear = m_crossFromYear->currentText().toInt();
        int crossScore = m_crossScoreInput->value();
        QString crossSubject = m_crossSubject->currentText();

        // Check cross-year score bounds
        if (!checkScoreInRange(crossScore, fromYear, crossSubject))
            return;

        auto equivalent = svc.convertScoreAcrossYears(
            "广东", crossScore, fromYear, toYear, crossSubject);

        m_crossResultTable->setRowCount(0);
        if (equivalent.has_value()) {
            m_crossResultTable->insertRow(0);
            m_crossResultTable->setItem(0, 0, new QTableWidgetItem(QString::number(fromYear)));

            // Show matched score if different from input
            QString scoreDisplay = QString::number(crossScore);
            if (equivalent->matchedScore != crossScore) {
                scoreDisplay += QString("(就近取%1)").arg(equivalent->matchedScore);
            }
            m_crossResultTable->setItem(0, 1, new QTableWidgetItem(scoreDisplay));
            m_crossResultTable->setItem(0, 2, new QTableWidgetItem(
                QString::number(equivalent->sourceRank)));
            m_crossResultTable->setItem(0, 3, new QTableWidgetItem(
                QString("%1分").arg(equivalent->equivalentScore)));

            // Show boundary warning if applicable
            if (equivalent->rankExtrapolated) {
                auto* warnItem = new QTableWidgetItem(
                    QString("⚠ %1").arg(equivalent->boundaryNote));
                warnItem->setForeground(QBrush(QColor("#e67e22")));
                m_crossResultTable->setItem(0, 3, warnItem);
            }
        }
    } else {
        m_scoreResultLabel->setText("未找到该年份的一分一段表数据");
    }
}

bool RankConverterWidget::checkScoreInRange(int score, int year, const QString& subject) {
    QSqlDatabase& db = Application::instance().database();
    QSqlQuery query(db);
    query.prepare("SELECT MIN(score), MAX(score) FROM score_rank_mapping "
                  "WHERE year = ? AND subject_group = ?");
    query.addBindValue(year);
    query.addBindValue(subject);
    if (!query.exec() || !query.next()) {
        return true; // can't determine range, allow
    }

    int minScore = query.value(0).toInt();
    int maxScore = query.value(1).toInt();

    if (minScore == 0 && maxScore == 0) {
        return true; // no data yet, allow
    }

    if (score < minScore) {
        QMessageBox::warning(this, "分数过低",
            QString("%1年 %2 最低分为 %3 分\n"
                    "您输入的 %4 分低于最低分，请重新输入。")
                .arg(year).arg(subject).arg(minScore).arg(score));
        return false;
    }

    if (score > maxScore) {
        QMessageBox::warning(this, "分数过高",
            QString("%1年 %2 最高分为 %3 分\n"
                    "您输入的 %4 分高于最高分，请重新输入。")
                .arg(year).arg(subject).arg(maxScore).arg(score));
        return false;
    }

    return true;
}

void RankConverterWidget::convertRankToScore() {
    RankConversionService svc(Application::instance().database());
    int rank = m_rankInput->value();
    int year = m_rankYearCombo->currentText().toInt();
    QString subject = m_rankSubjectCombo->currentText();

    auto srOpt = svc.rankToScore("广东", year, subject, rank);
    if (srOpt.has_value()) {
        m_rankResultLabel->setText(
            QString("%1年 %2 位次%3名 → 约%4分")
                .arg(year).arg(subject).arg(rank).arg(srOpt->score));
    } else {
        m_rankResultLabel->setText("未找到该年份的一分一段表数据");
    }
}

// ─── PDF import ─────────────────────────────────────────────
void RankConverterWidget::importPdf() {
    QString pdfPath = QFileDialog::getOpenFileName(
        this, "选择一分一段表 PDF", QString(),
        "PDF 文件 (*.pdf);;所有文件 (*.*)");
    if (pdfPath.isEmpty()) return;

    // Prompt for year and subject
    bool ok;
    int year = QInputDialog::getInt(this, "年份", "请输入年份:", 2025, 2020, 2030, 1, &ok);
    if (!ok) return;

    QStringList subjects = {"物理类", "历史类"};
    QString subject = QInputDialog::getItem(this, "选科", "请选择选科类别:",
                                             subjects, 0, false, &ok);
    if (!ok) return;

    m_importStatus->setText("正在转换PDF...");

    // Use pdftotext to extract text
    QProcess proc;
    proc.start("pdftotext", {"-layout", pdfPath, "-"});
    proc.waitForFinished(10000);

    QString text = QString::fromUtf8(proc.readAllStandardOutput());
    QString err = QString::fromUtf8(proc.readAllStandardError());

    if (text.trimmed().isEmpty()) {
        m_importStatus->setText("PDF转换失败: " + err.left(50));
        return;
    }

    if (!parseAndImport(text, year, "广东", subject)) {
        m_importStatus->setText("导入失败: 数据解析错误");
        return;
    }

    m_importStatus->setText(
        QString("已导入 %1年 %2 一分一段表").arg(year).arg(subject));
}

bool RankConverterWidget::parseAndImport(const QString& text, int year,
                                          const QString& province,
                                          const QString& subjectGroup) {
    // Parse the same format as the Python importer:
    // Each line: [score] [segment] [cumulative] [seg2] [cum2]
    struct Row { int score, seg, cum; };
    QVector<Row> rows;

    QStringList lines = text.split('\n');
    for (const QString& line : lines) {
        QString s = line.trimmed();
        if (s.isEmpty()) continue;

        // Skip page numbers and year headers
        static QRegularExpression pageRx("^\\d{1,2}$");
        if (pageRx.match(s).hasMatch()) continue;
        if (s == "2025" || s == "2024" || s == "2023" || s == "2022" || s == "2021") continue;

        // Extract all numbers
        static QRegularExpression numRx("\\d+");
        auto matches = numRx.globalMatch(s);
        QVector<int> nums;
        while (matches.hasNext())
            nums.append(matches.next().captured().toInt());

        if (nums.isEmpty()) continue;

        int score = nums[0];
        if (score < 100 || score > 750) continue;

        int seg = nums.size() >= 2 ? nums[1] : 0;
        int cum = nums.size() >= 3 ? nums[2] : 0;
        rows.append({score, seg, cum});
    }

    if (rows.size() < 50) return false;

    // Fix: propagate cumulative rank for rows with seg=0
    int prevCum = -1;
    for (auto& r : rows) {
        if (r.seg == 0 && r.cum == 0 && prevCum >= 0)
            r.cum = prevCum;
        if (r.cum > 0) prevCum = r.cum;
    }

    // Insert into database
    QSqlDatabase& db = Application::instance().database();
    QSqlQuery query(db);

    // Delete old data for same year/province/subject
    query.prepare("DELETE FROM score_rank_mapping WHERE year=? AND province=? AND subject_group=?");
    query.addBindValue(year);
    query.addBindValue(province);
    query.addBindValue(subjectGroup);
    query.exec();

    db.transaction();
    for (const auto& r : rows) {
        query.prepare("INSERT OR REPLACE INTO score_rank_mapping "
                      "(province, year, subject_group, score, segment_count, cumulative_rank) "
                      "VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(province);
        query.addBindValue(year);
        query.addBindValue(subjectGroup);
        query.addBindValue(r.score);
        query.addBindValue(r.seg);
        query.addBindValue(r.cum);
        if (!query.exec()) {
            qWarning() << "Import score-rank failed:" << query.lastError().text();
            db.rollback();
            return false;
        }
    }
    db.commit();

    return true;
}
