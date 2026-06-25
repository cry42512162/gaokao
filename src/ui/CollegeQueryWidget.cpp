#include "ui/CollegeQueryWidget.h"
#include "app/Application.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QMap>
#include <QSet>
#include <QBrush>
#include <QColor>
#include <QCheckBox>
#include <algorithm>

// Qt Charts
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QChart>
#include <QtCharts/QValueAxis>
#include <QtCharts/QCategoryAxis>

CollegeQueryWidget::CollegeQueryWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void CollegeQueryWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    // ─── Search bar ──────────────────────────────────────────
    auto* searchLayout = new QHBoxLayout;
    m_searchInput = new QLineEdit;
    m_searchInput->setPlaceholderText("输入院校名称搜索...");
    m_searchInput->setStyleSheet("padding: 10px; font-size: 14px; border: 1px solid #ccc; "
                                  "border-radius: 6px;");

    m_locationFilter = new QComboBox;
    m_locationFilter->setEditable(true);
    m_locationFilter->setMinimumWidth(120);
    m_locationFilter->lineEdit()->setPlaceholderText("城市筛选");

    m_typeFilter = new QComboBox;
    m_typeFilter->setMinimumWidth(120);
    m_typeFilter->addItem("全部类型");
    for (const auto& t : Constants::collegeTypes())
        m_typeFilter->addItem(t);

    auto* searchBtn = new QPushButton("搜索");
    searchBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                             "padding: 10px 20px; border-radius: 6px; font-weight: bold; } "
                             "QPushButton:hover { background: #2868b0; }");

    searchLayout->addWidget(m_searchInput);
    searchLayout->addWidget(m_locationFilter);
    searchLayout->addWidget(m_typeFilter);
    searchLayout->addWidget(searchBtn);
    mainLayout->addLayout(searchLayout);

    // ─── Splitter: result table + detail panel ───────────────
    auto* splitter = new QSplitter(Qt::Horizontal);

    // Left: result table
    m_resultModel = new QStandardItemModel(this);
    m_resultModel->setHorizontalHeaderLabels({"ID", "院校名称", "代码", "类型", "所在地", "标签"});
    m_resultTable = new QTableView;
    m_resultTable->setModel(m_resultModel);
    m_resultTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resultTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_resultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultTable->verticalHeader()->setVisible(false);
    m_resultTable->setColumnHidden(0, true); // hide ID column
    m_resultTable->horizontalHeader()->setStretchLastSection(true);
    m_resultTable->setStyleSheet("QTableView { border: 1px solid #ddd; gridline-color: #eee; "
                                 "selection-background-color: #d0e1fd; }");

    // Right: detail panel
    m_detailPanel = new QWidget;
    auto* detailLayout = new QVBoxLayout(m_detailPanel);

    m_detailName = new QLabel("选择一所院校查看详情");
    m_detailName->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50;");
    detailLayout->addWidget(m_detailName);

    m_detailInfo = new QLabel;
    m_detailInfo->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    detailLayout->addWidget(m_detailInfo);

    // Subject filter checkbox
    m_subjectFilter = new QCheckBox("符合选科");
    m_subjectFilter->setChecked(true);
    m_subjectFilter->setStyleSheet("font-weight: bold; color: #2c3e50;");
    detailLayout->addWidget(m_subjectFilter);

    // ─── Detail table with frozen columns ─────────────────
    // Two tables side-by-side: frozen (left) + year cols (right)
    auto* tablesRow = new QHBoxLayout;
    tablesRow->setSpacing(0);

    // Left: frozen columns (专业组代码, 专业名称, 选科)
    m_frozenModel = new QStandardItemModel(this);
    m_frozenTable = new QTableView;
    m_frozenTable->setModel(m_frozenModel);
    m_frozenTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_frozenTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_frozenTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_frozenTable->verticalHeader()->setVisible(false);
    m_frozenTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_frozenTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_frozenTable->setStyleSheet(
        "QTableView { border: 1px solid #ddd; border-right: 2px solid #aaa; "
        "gridline-color: #eee; background: #fafbfc; }"
        "QTableView::item:selected { background: #d0e1fd; }");
    tablesRow->addWidget(m_frozenTable);

    // Right: year columns (scrollable)
    m_yearModel = new QStandardItemModel(this);
    m_yearTable = new QTableView;
    m_yearTable->setModel(m_yearModel);
    m_yearTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_yearTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_yearTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_yearTable->verticalHeader()->setVisible(false);
    m_yearTable->setStyleSheet(
        "QTableView { border: 1px solid #ddd; gridline-color: #eee; }"
        "QTableView::item:selected { background: #d0e1fd; }");
    tablesRow->addWidget(m_yearTable, 1);

    // Synchronize vertical scrolling
    QObject::connect(m_yearTable->verticalScrollBar(), &QScrollBar::valueChanged,
                     m_frozenTable->verticalScrollBar(), &QScrollBar::setValue);
    QObject::connect(m_frozenTable->verticalScrollBar(), &QScrollBar::valueChanged,
                     m_yearTable->verticalScrollBar(), &QScrollBar::setValue);

    // Sync selection
    QObject::connect(m_frozenTable->selectionModel(), &QItemSelectionModel::selectionChanged,
        m_frozenTable, [this]() {
            auto idx = m_frozenTable->currentIndex();
            if (idx.isValid())
                m_yearTable->selectRow(idx.row());
        });
    QObject::connect(m_yearTable->selectionModel(), &QItemSelectionModel::selectionChanged,
        m_yearTable, [this]() {
            auto idx = m_yearTable->currentIndex();
            if (idx.isValid())
                m_frozenTable->selectRow(idx.row());
        });

    detailLayout->addLayout(tablesRow, 1);

    // Chart
    m_chartView = new QChartView;
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(250);
    detailLayout->addWidget(m_chartView);

    splitter->addWidget(m_resultTable);
    splitter->addWidget(m_detailPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter);

    // ─── Connections ─────────────────────────────────────────
    connect(searchBtn, &QPushButton::clicked, this, [this]() {
        searchCollege(m_searchInput->text().trimmed());
    });
    connect(m_searchInput, &QLineEdit::returnPressed, this, [this]() {
        searchCollege(m_searchInput->text().trimmed());
    });
    connect(m_resultTable, &QTableView::clicked, this, [this](const QModelIndex& index) {
        int row = index.row();
        int collegeId = m_resultModel->item(row, 0)->text().toInt();
        showCollegeDetail(collegeId);
    });
    connect(m_subjectFilter, &QCheckBox::toggled, this, &CollegeQueryWidget::applySubjectFilter);
}

void CollegeQueryWidget::searchCollege(const QString& keyword) {
    CollegeDao dao(Application::instance().database());
    auto colleges = dao.search(keyword,
                                m_locationFilter->currentText(),
                                m_typeFilter->currentIndex() > 0
                                    ? m_typeFilter->currentText() : QString());

    m_resultModel->removeRows(0, m_resultModel->rowCount());
    for (const auto& c : colleges) {
        QList<QStandardItem*> row;
        row << new QStandardItem(QString::number(c.id))
            << new QStandardItem(c.name)
            << new QStandardItem(c.code)
            << new QStandardItem(c.type)
            << new QStandardItem(c.location)
            << new QStandardItem(c.typeLabel());
        m_resultModel->appendRow(row);
    }
}

void CollegeQueryWidget::showCollegeDetail(int collegeId) {
    CollegeDao collegeDao(Application::instance().database());
    AdmissionDao admissionDao(Application::instance().database());

    auto college = collegeDao.findById(collegeId);
    if (!college.has_value())
        return;

    // ─── Fetch per-major records (exclude overall lines) ──
    auto allRecords = admissionDao.findByCollege(collegeId);
    auto overallRecords = admissionDao.findOverallByCollege(collegeId);

    // Filter to per-major only
    QVector<AdmissionRecord> majorRecords;
    for (const auto& r : allRecords) {
        if (!r.majorName.isEmpty())
            majorRecords.append(r);
    }

    // ─── Determine available years (desc, max 3 recent) ──
    QSet<int> yearSet;
    for (const auto& r : majorRecords)
        if (r.year > 0) yearSet.insert(r.year);

    m_pivotYears.clear();
    QVector<int> sortedYears(yearSet.begin(), yearSet.end());
    std::sort(sortedYears.begin(), sortedYears.end(), std::greater<int>());
    if (sortedYears.size() > 3)
        sortedYears.resize(3);
    m_pivotYears = sortedYears;

    // ─── Group by (groupCode, majorName, subjectGroup) ────
    // Key = "code|name|subject"
    struct PivotRow {
        QString groupCode;
        QString majorName;
        QString subjectGroup;     // 首选科目
        QString secondarySubject; // 再选科目
        QMap<int, int> minRanks;
        QMap<int, int> avgRanks;
        QMap<int, double> minScores;
        QMap<int, double> avgScores;
        QMap<int, int> quotas;
    };

    QMap<QString, PivotRow> pivotMap;
    for (const auto& r : majorRecords) {
        // Include secondary subject in grouping key
        QString key = QString("%1|%2|%3|%4")
            .arg(r.majorGroupCode, r.majorName, r.subjectGroup, r.secondarySubject);
        if (!pivotMap.contains(key)) {
            PivotRow pr;
            pr.groupCode = r.majorGroupCode;
            pr.majorName = r.majorName;
            pr.subjectGroup = r.subjectGroup;
            pr.secondarySubject = r.secondarySubject;
            pivotMap[key] = pr;
        }
        auto& pr = pivotMap[key];
        if (r.minRank > 0) pr.minRanks[r.year] = r.minRank;
        if (r.avgRank > 0) pr.avgRanks[r.year] = r.avgRank;
        if (r.minScore > 0) pr.minScores[r.year] = r.minScore;
        if (r.avgScore > 0) pr.avgScores[r.year] = r.avgScore;
        if (r.enrollmentQuota > 0) pr.quotas[r.year] = r.enrollmentQuota;
    }

    auto pivotRows = pivotMap.values();
    // Sort: by groupCode then majorName
    std::sort(pivotRows.begin(), pivotRows.end(),
        [](const PivotRow& a, const PivotRow& b) {
            if (a.groupCode != b.groupCode)
                return a.groupCode < b.groupCode;
            return a.majorName < b.majorName;
        });

    // ─── Update header ──────────────────────────────────
    m_detailName->setText(college->name);
    m_detailInfo->setText(QString("%1 | %2 | %3 | %4个专业组 | 覆盖%5年")
        .arg(college->location, college->type, college->typeLabel())
        .arg(pivotRows.size())
        .arg(m_pivotYears.size()));

    // ─── Build frozen table model ───────────────────────
    m_frozenModel->clear();
    m_frozenModel->setColumnCount(3);
    m_frozenModel->setHorizontalHeaderLabels(
        {"代码", "专业名称", "选科"});

    for (const auto& pr : pivotRows) {
        // Show "首选/再选" e.g., "物理/化学" or "物理/不限"
        QString subjectDisplay = pr.subjectGroup;
        if (!pr.secondarySubject.isEmpty() && pr.secondarySubject != "不限") {
            subjectDisplay += "/" + pr.secondarySubject;
        }
        QList<QStandardItem*> row;
        row << new QStandardItem(pr.groupCode.isEmpty() ? "-" : pr.groupCode)
            << new QStandardItem(pr.majorName)
            << new QStandardItem(subjectDisplay);
        m_frozenModel->appendRow(row);
    }

    // Set frozen column widths
    m_frozenTable->setColumnWidth(0, 64);    // 专业组代码
    m_frozenTable->setColumnWidth(1, 150);   // 专业名称
    m_frozenTable->setColumnWidth(2, 44);    // 选科
    m_frozenTable->setFixedWidth(266);
    // Allow user to resize columns
    m_frozenTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_frozenTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_frozenTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);

    // ─── Build year table model ─────────────────────────
    m_yearModel->clear();
    // Each year: 最低排位, 平均排位, 最低分, 平均分, 录取人数 = 5 cols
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

    for (const auto& pr : pivotRows) {
        QList<QStandardItem*> row;
        for (int year : m_pivotYears) {
            auto mkIntItem = [](int val) -> QStandardItem* {
                if (val > 0)
                    return new QStandardItem(QString::number(val));
                auto* item = new QStandardItem("-");
                item->setForeground(QBrush(QColor("#ccc")));
                return item;
            };
            auto mkDblItem = [](double val) -> QStandardItem* {
                if (val > 0)
                    return new QStandardItem(QString::number(val, 'f', 0));
                auto* item = new QStandardItem("-");
                item->setForeground(QBrush(QColor("#ccc")));
                return item;
            };
            row << mkIntItem(pr.minRanks.value(year, 0))
                << mkIntItem(pr.avgRanks.value(year, 0))
                << mkDblItem(pr.minScores.value(year, 0))
                << mkDblItem(pr.avgScores.value(year, 0))
                << mkIntItem(pr.quotas.value(year, 0));
        }
        m_yearModel->appendRow(row);
    }

    // Set year column widths
    for (int c = 0; c < yearCols; ++c) {
        m_yearTable->setColumnWidth(c, 72);
        m_yearTable->horizontalHeader()->setSectionResizeMode(c, QHeaderView::Interactive);
    }
    m_yearTable->horizontalHeader()->setStretchLastSection(true);

    // ─── Sync row heights between tables ────────────────
    // Both tables select the same row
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

    // ─── Update chart: overall min_rank trend ───────────
    auto* chart = new QChart;
    chart->setTitle(QString("%1 — 最低录取位次趋势").arg(college->name));
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QMap<QString, QLineSeries*> seriesMap;
    for (const auto& r : overallRecords) {
        QString key = r.subjectGroup.isEmpty() ? "不限" : r.subjectGroup;
        if (!seriesMap.contains(key)) {
            seriesMap[key] = new QLineSeries;
            seriesMap[key]->setName(key);
            seriesMap[key]->setPointsVisible(true);
        }
        if (r.minRank > 0) {
            seriesMap[key]->append(r.year, r.minRank);
        }
    }

    for (auto* series : seriesMap.values())
        chart->addSeries(series);

    chart->createDefaultAxes();
    auto* axisY = qobject_cast<QValueAxis*>(chart->axes(Qt::Vertical).first());
    if (axisY) {
        axisY->setTitleText("位次（越低越好）");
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

    // Apply subject filter
    applySubjectFilter();
}

// Helper: does the record's secondary requirement match user's two secondaries?
static bool secondaryMatches(const QString& recSecondary, const QString& u1, const QString& u2) {
    if (recSecondary.isEmpty() || recSecondary == "不限")
        return true;  // record has no restriction

    // Handle "化学或生物" → user needs either
    if (recSecondary.contains("或")) {
        for (const auto& opt : recSecondary.split("或")) {
            if (u1 == opt.trimmed() || u2 == opt.trimmed()) return true;
        }
        return false;
    }

    // Handle "化学和生物" → user needs both
    if (recSecondary.contains("和")) {
        for (const auto& req : recSecondary.split("和")) {
            if (u1 != req.trimmed() && u2 != req.trimmed()) return false;
        }
        return true;
    }

    // Single subject
    return (u1 == recSecondary || u2 == recSecondary);
}

void CollegeQueryWidget::applySubjectFilter() {
    const User* user = Application::instance().currentUser();
    if (!user) return;

    QString userPrimary = user->primarySubject;
    QString userSec1 = user->secondarySubject1;
    QString userSec2 = user->secondarySubject2;
    bool filterOn = m_subjectFilter->isChecked();

    for (int i = 0; i < m_frozenModel->rowCount(); ++i) {
        auto* subjItem = m_frozenModel->item(i, 2); // "选科" column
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
        bool secMatch = secondaryMatches(recSecondary, userSec1, userSec2);

        bool matches = primaryMatch && secMatch;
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
        } else if (!filterOn && matches) {
            for (int c = 0; c < m_frozenModel->columnCount(); ++c) {
                auto* cell = m_frozenModel->item(i, c);
                if (cell) cell->setForeground(QBrush(QColor("#000")));
            }
            for (int c = 0; c < m_yearModel->columnCount(); ++c) {
                auto* cell = m_yearModel->item(i, c);
                if (cell) cell->setForeground(QBrush(QColor("#000")));
            }
        }
    }
}
