#include "ui/ComparisonWidget.h"
#include "app/Application.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QHeaderView>
#include <QScrollBar>
#include <QMap>
#include <QSet>
#include <QBrush>
#include <QColor>
#include <QCheckBox>
#include <algorithm>

#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QChart>
#include <QtCharts/QValueAxis>

ComparisonWidget::ComparisonWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void ComparisonWidget::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(10);

    // ─── Left panel ─────────────────────────────────────────
    auto* leftPanel = new QWidget;
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    auto* title = new QLabel("对比设置");
    title->setStyleSheet("font-size: 15px; font-weight: bold; color: #2c3e50;");
    leftLayout->addWidget(title);

    // College name input
    m_addInput = new QLineEdit;
    m_addInput->setPlaceholderText("输入院校名称后按回车查询...");
    leftLayout->addWidget(m_addInput);

    // Major picker table (hidden until college is searched)
    auto* pickerLabel = new QLabel("▼ 该院校专业列表（点击选中自动填入）");
    pickerLabel->setStyleSheet("font-size: 11px; color: #888;");
    leftLayout->addWidget(pickerLabel);

    m_pickerModel = new QStandardItemModel;
    m_pickerModel->setHorizontalHeaderLabels({"专业组代码", "专业名称", "选科"});
    m_majorPicker = new QTableView;
    m_majorPicker->setModel(m_pickerModel);
    m_majorPicker->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_majorPicker->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_majorPicker->setSelectionMode(QAbstractItemView::SingleSelection);
    m_majorPicker->verticalHeader()->setVisible(false);
    m_majorPicker->setMaximumHeight(200);
    m_majorPicker->setColumnWidth(0, 56);
    m_majorPicker->setColumnWidth(1, 130);
    m_majorPicker->setColumnWidth(2, 36);
    m_majorPicker->setStyleSheet("QTableView { border: 1px solid #ddd; font-size: 12px; }"
                                 "QTableView::item:selected { background: #3377cc; color: white; }");
    leftLayout->addWidget(m_majorPicker);

    // Code + Major inputs (auto-filled from picker)
    auto* codeMajorRow = new QHBoxLayout;
    m_codeInput = new QLineEdit;
    m_codeInput->setPlaceholderText("专业组代码");
    m_codeInput->setMaximumWidth(70);
    m_majorInput = new QLineEdit;
    m_majorInput->setPlaceholderText("专业名称");
    codeMajorRow->addWidget(m_codeInput);
    codeMajorRow->addWidget(m_majorInput);
    leftLayout->addLayout(codeMajorRow);

    // Add button
    auto* addRow = new QHBoxLayout;
    auto* addBtn = new QPushButton("添加到对比列表");
    addBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                          "padding: 8px; border-radius: 4px; font-weight: bold; }");
    addRow->addWidget(addBtn);
    leftLayout->addLayout(addRow);

    // Selected list
    auto* selLabel = new QLabel("已选对比项 (2-6):");
    selLabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #555; margin-top: 6px;");
    leftLayout->addWidget(selLabel);

    m_selectedList = new QListWidget;
    m_selectedList->setStyleSheet("QListWidget { border: 1px solid #ddd; border-radius: 4px; } "
                                  "QListWidget::item { padding: 6px; font-size: 12px; }");
    leftLayout->addWidget(m_selectedList);

    // Action buttons
    auto* actionRow = new QHBoxLayout;
    auto* removeBtn = new QPushButton("移除");
    auto* compareBtn = new QPushButton("开始对比");
    compareBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; "
                              "padding: 8px 18px; border-radius: 4px; font-weight: bold; }");
    actionRow->addWidget(removeBtn);
    actionRow->addWidget(compareBtn);
    leftLayout->addLayout(actionRow);

    leftPanel->setFixedWidth(290);
    mainLayout->addWidget(leftPanel);

    // ─── Right: comparison results ──────────────────────────
    auto* rightPanel = new QWidget;
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);

    auto* resultTitle = new QLabel("对比结果");
    resultTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #2c3e50;");
    rightLayout->addWidget(resultTitle);

    m_subjectFilter = new QCheckBox("符合选科");
    m_subjectFilter->setChecked(true);
    m_subjectFilter->setStyleSheet("font-weight: bold; color: #2c3e50;");
    rightLayout->addWidget(m_subjectFilter);

    // Frozen + Year tables
    auto* tablesRow = new QHBoxLayout;
    tablesRow->setSpacing(0);

    m_frozenModel = new QStandardItemModel(this);
    m_frozenTable = new QTableView;
    m_frozenTable->setModel(m_frozenModel);
    m_frozenTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_frozenTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_frozenTable->verticalHeader()->setVisible(false);
    m_frozenTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_frozenTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_frozenTable->setStyleSheet(
        "QTableView { border: 1px solid #ddd; border-right: 2px solid #aaa; "
        "gridline-color: #eee; background: #fafbfc; }"
        "QTableView::item:selected { background: #d0e1fd; }");
    tablesRow->addWidget(m_frozenTable);

    m_yearModel = new QStandardItemModel(this);
    m_yearTable = new QTableView;
    m_yearTable->setModel(m_yearModel);
    m_yearTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_yearTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_yearTable->verticalHeader()->setVisible(false);
    m_yearTable->setStyleSheet(
        "QTableView { border: 1px solid #ddd; gridline-color: #eee; }"
        "QTableView::item:selected { background: #d0e1fd; }");
    tablesRow->addWidget(m_yearTable, 1);

    QObject::connect(m_yearTable->verticalScrollBar(), &QScrollBar::valueChanged,
                     m_frozenTable->verticalScrollBar(), &QScrollBar::setValue);
    QObject::connect(m_frozenTable->verticalScrollBar(), &QScrollBar::valueChanged,
                     m_yearTable->verticalScrollBar(), &QScrollBar::setValue);

    rightLayout->addLayout(tablesRow, 1);

    m_chartView = new QChartView;
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(280);
    rightLayout->addWidget(m_chartView);

    mainLayout->addWidget(rightPanel, 1);

    // ─── Connections ─────────────────────────────────────────
    connect(m_addInput, &QLineEdit::returnPressed, this, &ComparisonWidget::onCollegeNameEntered);
    connect(m_majorPicker, &QTableView::clicked, this, [this](const QModelIndex& idx) {
        onMajorPicked(idx.row());
    });
    connect(addBtn, &QPushButton::clicked, this, &ComparisonWidget::addCollege);
    connect(removeBtn, &QPushButton::clicked, this, &ComparisonWidget::removeSelected);
    connect(compareBtn, &QPushButton::clicked, this, &ComparisonWidget::runComparison);
    connect(m_subjectFilter, &QCheckBox::toggled, this, &ComparisonWidget::applySubjectFilter);
}

// ─── Fetch and show majors for the entered college ─────────
void ComparisonWidget::onCollegeNameEntered() {
    QString name = m_addInput->text().trimmed();
    if (name.isEmpty()) return;

    CollegeDao collegeDao(Application::instance().database());
    AdmissionDao admissionDao(Application::instance().database());

    auto collegeOpt = collegeDao.findByName(name);
    if (!collegeOpt.has_value()) {
        auto results = collegeDao.search(name);
        if (results.isEmpty()) {
            QMessageBox::information(this, "提示", "未找到该院校");
            return;
        }
        collegeOpt = results.first();
    }

    auto records = admissionDao.findByCollege(collegeOpt->id);

    // Deduplicate by (groupCode, majorName, subjectGroup)
    struct MajorKey {
        QString code, name, subject;
        bool operator<(const MajorKey& o) const {
            if (code != o.code) return code < o.code;
            if (name != o.name) return name < o.name;
            return subject < o.subject;
        }
    };
    QSet<QString> seen;
    QVector<std::tuple<QString, QString, QString>> majors; // code, name, subject

    for (const auto& r : records) {
        if (r.majorName.isEmpty()) continue;
        QString key = QString("%1|%2|%3").arg(r.majorGroupCode, r.majorName, r.subjectGroup);
        if (seen.contains(key)) continue;
        seen.insert(key);
        majors.append({r.majorGroupCode, r.majorName, r.subjectGroup});
    }

    std::sort(majors.begin(), majors.end());

    m_pickerModel->removeRows(0, m_pickerModel->rowCount());
    for (const auto& [code, name, subject] : majors) {
        QList<QStandardItem*> row;
        row << new QStandardItem(code.isEmpty() ? "-" : code)
            << new QStandardItem(name)
            << new QStandardItem(subject);
        m_pickerModel->appendRow(row);
    }

    if (majors.isEmpty()) {
        QMessageBox::information(this, "提示",
            QString("「%1」暂无专业组数据").arg(collegeOpt->name));
    }
}

// ─── Auto-fill code and major from picker ──────────────────
void ComparisonWidget::onMajorPicked(int row) {
    if (row < 0 || row >= m_pickerModel->rowCount()) return;

    QString code = m_pickerModel->item(row, 0)->text();
    QString major = m_pickerModel->item(row, 1)->text();

    m_codeInput->setText(code == "-" ? "" : code);
    m_majorInput->setText(major);
}

// ─── Add to comparison list ────────────────────────────────
void ComparisonWidget::addCollege() {
    QString name = m_addInput->text().trimmed();
    QString code = m_codeInput->text().trimmed();
    QString major = m_majorInput->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "输入不完整", "请输入院校名称并查询");
        m_addInput->setFocus();
        return;
    }
    if (code.isEmpty()) {
        QMessageBox::warning(this, "输入不完整", "请选择或输入专业组代码");
        m_codeInput->setFocus();
        return;
    }
    if (major.isEmpty()) {
        QMessageBox::warning(this, "输入不完整", "请选择或输入专业名称");
        m_majorInput->setFocus();
        return;
    }

    // Check duplicates
    QString displayText = QString("%1 · %2 · %3").arg(name, code, major);
    for (int i = 0; i < m_selectedList->count(); ++i) {
        if (m_selectedList->item(i)->text() == displayText) return;
    }
    if (m_selectedList->count() >= 6) {
        QMessageBox::warning(this, "提示", "最多对比6项");
        return;
    }

    auto* item = new QListWidgetItem(displayText);
    item->setData(Qt::UserRole, name);
    item->setData(Qt::UserRole + 1, code);
    item->setData(Qt::UserRole + 2, major);
    m_selectedList->addItem(item);
}

void ComparisonWidget::removeSelected() {
    auto items = m_selectedList->selectedItems();
    for (auto* item : items) {
        delete m_selectedList->takeItem(m_selectedList->row(item));
    }
}

// ─── Run comparison (unchanged core logic) ─────────────────
void ComparisonWidget::runComparison() {
    if (m_selectedList->count() < 2) {
        QMessageBox::warning(this, "提示", "请至少选择2项进行对比");
        return;
    }

    CollegeDao collegeDao(Application::instance().database());
    AdmissionDao admissionDao(Application::instance().database());

    struct MajorData {
        QString collegeName;
        QString location;
        QString groupCode;
        QString majorName;
        QString subjectGroup;
        QString secondarySubject;
        QMap<int, int> minRanks;
        QMap<int, int> avgRanks;
        QMap<int, double> minScores;
        QMap<int, double> avgScores;
        QMap<int, int> quotas;
    };

    QVector<MajorData> allMajors;
    QSet<int> yearSet;

    for (int i = 0; i < m_selectedList->count(); ++i) {
        QString name = m_selectedList->item(i)->data(Qt::UserRole).toString();
        QString code = m_selectedList->item(i)->data(Qt::UserRole + 1).toString();
        QString majorName = m_selectedList->item(i)->data(Qt::UserRole + 2).toString();

        auto collegeOpt = collegeDao.findByName(name);
        if (!collegeOpt.has_value()) {
            auto results = collegeDao.search(name);
            if (results.isEmpty()) continue;
            collegeOpt = results.first();
        }

        // Fetch per-major records matching code & major name
        auto allRecords = admissionDao.findByCollege(collegeOpt->id);

        // Group by (groupCode, majorName, subjectGroup)
        QMap<QString, MajorData> grouped;
        for (const auto& r : allRecords) {
            if (r.majorGroupCode != code) continue;
            if (r.majorName != majorName) continue;
            if (r.majorName.isEmpty()) continue;

            QString key = QString("%1|%2|%3|%4")
                .arg(r.majorGroupCode, r.majorName, r.subjectGroup, r.secondarySubject);
            if (!grouped.contains(key)) {
                MajorData md;
                md.collegeName = collegeOpt->name;
                md.location = collegeOpt->location;
                md.groupCode = r.majorGroupCode;
                md.majorName = r.majorName;
                md.subjectGroup = r.subjectGroup;
                md.secondarySubject = r.secondarySubject;
                grouped[key] = md;
            }
            auto& md = grouped[key];
            if (r.minRank > 0) md.minRanks[r.year] = r.minRank;
            if (r.avgRank > 0) md.avgRanks[r.year] = r.avgRank;
            if (r.minScore > 0) md.minScores[r.year] = r.minScore;
            if (r.avgScore > 0) md.avgScores[r.year] = r.avgScore;
            if (r.enrollmentQuota > 0) md.quotas[r.year] = r.enrollmentQuota;
            yearSet.insert(r.year);
        }

        for (const auto& md : grouped.values())
            allMajors.append(md);
    }

    if (allMajors.isEmpty()) {
        QMessageBox::information(this, "提示", "无匹配数据");
        return;
    }

    // ─── Determine years ────────────────────────────────────
    m_pivotYears.clear();
    QVector<int> sortedYears(yearSet.begin(), yearSet.end());
    std::sort(sortedYears.begin(), sortedYears.end(), std::greater<int>());
    if (sortedYears.size() > 3) sortedYears.resize(3);
    m_pivotYears = sortedYears;

    // ─── Frozen table ───────────────────────────────────────
    m_frozenModel->clear();
    m_frozenModel->setColumnCount(4);
    m_frozenModel->setHorizontalHeaderLabels({"院校", "代码", "专业名称", "选科"});

    for (const auto& md : allMajors) {
        QString subjDisplay = md.subjectGroup;
        if (!md.secondarySubject.isEmpty() && md.secondarySubject != "不限") {
            subjDisplay += "/" + md.secondarySubject;
        }
        QList<QStandardItem*> row;
        row << new QStandardItem(md.collegeName)
            << new QStandardItem(md.groupCode.isEmpty() ? "-" : md.groupCode)
            << new QStandardItem(md.majorName)
            << new QStandardItem(subjDisplay);
        m_frozenModel->appendRow(row);
    }

    m_frozenTable->setColumnWidth(0, 80);    // 院校
    m_frozenTable->setColumnWidth(1, 48);    // 代码
    m_frozenTable->setColumnWidth(2, 136);   // 专业名称
    m_frozenTable->setColumnWidth(3, 42);    // 选科
    m_frozenTable->setFixedWidth(314);
    m_frozenTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_frozenTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_frozenTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_frozenTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);

    // ─── Year pivot table ───────────────────────────────────
    m_yearModel->clear();
    const int COLS_PER_YEAR = 5;
    int yearCols = m_pivotYears.size() * COLS_PER_YEAR;
    m_yearModel->setColumnCount(yearCols);

    QStringList yearHeaders;
    for (int year : m_pivotYears) {
        yearHeaders << QString::fromUtf8("%1\n最低排位").arg(year % 100)
                    << QString::fromUtf8("%1\n平均排位").arg(year % 100)
                    << QString::fromUtf8("%1\n最低分").arg(year % 100)
                    << QString::fromUtf8("%1\n平均分").arg(year % 100)
                    << QString::fromUtf8("%1\n人数").arg(year % 100);
    }
    m_yearModel->setHorizontalHeaderLabels(yearHeaders);

    for (const auto& md : allMajors) {
        QList<QStandardItem*> row;
        for (int year : m_pivotYears) {
            auto mkInt = [](int v) -> QStandardItem* {
                if (v > 0) return new QStandardItem(QString::number(v));
                auto* item = new QStandardItem("-");
                item->setForeground(QBrush(QColor("#ccc")));
                return item;
            };
            auto mkDbl = [](double v) -> QStandardItem* {
                if (v > 0) return new QStandardItem(QString::number(v, 'f', 0));
                auto* item = new QStandardItem("-");
                item->setForeground(QBrush(QColor("#ccc")));
                return item;
            };
            row << mkInt(md.minRanks.value(year, 0))
                << mkInt(md.avgRanks.value(year, 0))
                << mkDbl(md.minScores.value(year, 0))
                << mkDbl(md.avgScores.value(year, 0))
                << mkInt(md.quotas.value(year, 0));
        }
        m_yearModel->appendRow(row);
    }

    for (int c = 0; c < yearCols; ++c) {
        m_yearTable->setColumnWidth(c, 72);
        m_yearTable->horizontalHeader()->setSectionResizeMode(c, QHeaderView::Interactive);
    }
    m_yearTable->horizontalHeader()->setStretchLastSection(true);

    // ─── Sync selection ─────────────────────────────────────
    QObject::connect(m_frozenTable->selectionModel(), &QItemSelectionModel::currentRowChanged,
        m_yearTable, [this](const QModelIndex&, const QModelIndex&) {
            auto idx = m_frozenTable->currentIndex();
            if (idx.isValid()) m_yearTable->selectRow(idx.row());
        });
    QObject::connect(m_yearTable->selectionModel(), &QItemSelectionModel::currentRowChanged,
        m_frozenTable, [this](const QModelIndex&, const QModelIndex&) {
            auto idx = m_yearTable->currentIndex();
            if (idx.isValid()) m_frozenTable->selectRow(idx.row());
        });

    // ─── Chart ──────────────────────────────────────────────
    auto* chart = new QChart;
    chart->setTitle("专业最低录取位次对比");
    chart->setAnimationOptions(QChart::SeriesAnimations);

    for (const auto& md : allMajors) {
        auto* series = new QLineSeries;
        QString label = QString("%1:%2").arg(md.collegeName, md.majorName);
        if (label.length() > 30) label = label.left(27) + "...";
        series->setName(label);
        series->setPointsVisible(true);
        for (int year : m_pivotYears) {
            if (md.minRanks.contains(year)) {
                series->append(year, md.minRanks[year]);
            }
        }
        chart->addSeries(series);
    }

    chart->createDefaultAxes();
    auto* axisY = qobject_cast<QValueAxis*>(chart->axes(Qt::Vertical).first());
    if (axisY) {
        axisY->setTitleText("最低录取位次（越低越好）");
        axisY->setReverse(true);
        axisY->setLabelFormat("%d");
    }
    auto* axisX = qobject_cast<QValueAxis*>(chart->axes(Qt::Horizontal).first());
    if (axisX) {
        axisX->setTitleText("年份");
        axisX->setLabelFormat("%d");
    }

    auto* oldChart = m_chartView->chart();
    m_chartView->setChart(chart);
    if (oldChart) delete oldChart;

    applySubjectFilter();
}

void ComparisonWidget::applySubjectFilter() {
    const User* user = Application::instance().currentUser();
    if (!user) return;

    QString userPrimary = user->primarySubject;
    QString userSec1 = user->secondarySubject1;
    QString userSec2 = user->secondarySubject2;
    bool filterOn = m_subjectFilter->isChecked();

    for (int i = 0; i < m_frozenModel->rowCount(); ++i) {
        auto* subjItem = m_frozenModel->item(i, 3);
        if (!subjItem) continue;

        QString recordSubjects = subjItem->text();
        QStringList parts = recordSubjects.split("/");
        QString recPrimary = parts.value(0);
        QString recSecondary = parts.value(1);

        // Normalize: "物理类" ↔ "物理", "历史类" ↔ "历史"
        auto norm = [](const QString& s) -> QString {
            QString n = s;
            n.remove("类");
            return n.trimmed();
        };
        bool primaryMatch = recPrimary.isEmpty() || norm(recPrimary) == norm(userPrimary);

        auto secMatch = [](const QString& recSec, const QString& u1, const QString& u2) -> bool {
            if (recSec.isEmpty() || recSec == "不限") return true;
            if (recSec.contains("或")) {
                for (auto& opt : recSec.split("或")) {
                    if (u1 == opt.trimmed() || u2 == opt.trimmed()) return true;
                }
                return false;
            }
            if (recSec.contains("和")) {
                for (auto& req : recSec.split("和")) {
                    if (u1 != req.trimmed() && u2 != req.trimmed()) return false;
                }
                return true;
            }
            return (u1 == recSec || u2 == recSec);
        };

        bool matches = primaryMatch && secMatch(recSecondary, userSec1, userSec2);
        bool hidden = filterOn && !matches;

        m_frozenTable->setRowHidden(i, hidden);
        m_yearTable->setRowHidden(i, hidden);

        if (!filterOn && !matches) {
            for (int c = 0; c < m_frozenModel->columnCount(); ++c) {
                auto* cell = m_frozenModel->item(i, c);
                if (cell) cell->setForeground(QBrush(QColor("#e74c3c")));
            }
            for (int c = 0; c < m_yearModel->columnCount(); ++c) {
                auto* cell = m_yearModel->item(i, c);
                if (cell) cell->setForeground(QBrush(QColor("#e74c3c")));
            }
        }
    }
}
