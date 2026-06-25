#include "ui/RecommendationWidget.h"
#include "app/Application.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QPdfWriter>
#include <QPainter>
#include <QTextDocument>
#include <QSet>
#include <QBrush>
#include <QColor>
#include <QDateTime>
#include <algorithm>

RecommendationWidget::RecommendationWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void RecommendationWidget::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(10);

    // ─── Left: Input panel ──────────────────────────────────
    auto* leftPanel = new QWidget;
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    auto* title = new QLabel("添加志愿");
    title->setStyleSheet("font-size: 15px; font-weight: bold; color: #2c3e50;");
    leftLayout->addWidget(title);

    m_addInput = new QLineEdit;
    m_addInput->setPlaceholderText("输入院校名称后按回车...");
    leftLayout->addWidget(m_addInput);

    auto* pickerLabel = new QLabel("▼ 该院校专业列表（点击选中）");
    pickerLabel->setStyleSheet("font-size: 11px; color: #888;");
    leftLayout->addWidget(pickerLabel);

    m_pickerModel = new QStandardItemModel;
    m_pickerModel->setHorizontalHeaderLabels({"代码", "专业名称", "选科"});
    m_majorPicker = new QTableView;
    m_majorPicker->setModel(m_pickerModel);
    m_majorPicker->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_majorPicker->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_majorPicker->setSelectionMode(QAbstractItemView::SingleSelection);
    m_majorPicker->verticalHeader()->setVisible(false);
    m_majorPicker->setColumnWidth(0, 50);
    m_majorPicker->setColumnWidth(1, 130);
    m_majorPicker->setColumnWidth(2, 42);
    m_majorPicker->setStyleSheet("QTableView { border: 1px solid #ddd; font-size: 12px; }"
                                 "QTableView::item:selected { background: #3377cc; color: white; }");
    leftLayout->addWidget(m_majorPicker, 1);

    m_addBtn = new QPushButton("确认添加此志愿");
    m_addBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; "
                            "padding: 10px; border-radius: 4px; font-weight: bold; }");
    m_addBtn->setEnabled(false);
    leftLayout->addWidget(m_addBtn);

    leftPanel->setFixedWidth(270);
    mainLayout->addWidget(leftPanel);

    // ─── Right: Draft list ──────────────────────────────────
    auto* rightPanel = new QWidget;
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);

    auto* rightTitle = new QLabel("志愿草稿");
    rightTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #2c3e50;");
    rightLayout->addWidget(rightTitle);

    m_countLabel = new QLabel("共 0/47 条志愿");
    m_countLabel->setStyleSheet("color: #888; font-size: 12px;");
    rightLayout->addWidget(m_countLabel);

    // Draft table
    m_draftModel = new QStandardItemModel;
    m_draftModel->setHorizontalHeaderLabels({"序号", "院校名称", "专业组代码", "专业名称", "选科", "年份"});
    m_draftTable = new QTableView;
    m_draftTable->setModel(m_draftModel);
    m_draftTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_draftTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_draftTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_draftTable->verticalHeader()->setVisible(false);
    m_draftTable->verticalHeader()->setDefaultSectionSize(28);  // taller rows
    m_draftTable->setColumnWidth(0, 50);
    m_draftTable->setColumnWidth(1, 160);
    m_draftTable->setColumnWidth(2, 80);
    m_draftTable->setColumnWidth(3, 250);
    m_draftTable->setColumnWidth(4, 60);
    m_draftTable->setColumnWidth(5, 60);
    m_draftTable->horizontalHeader()->setStretchLastSection(true);
    m_draftTable->setStyleSheet("QTableView { border: 1px solid #ddd; font-size: 14px; }"
                                "QTableView::item:selected { background: #d0e1fd; }");
    rightLayout->addWidget(m_draftTable, 1);

    // ─── Buttons row ────────────────────────────────────────
    auto* btnRow = new QHBoxLayout;
    m_upBtn = new QPushButton("↑ 上移");
    m_downBtn = new QPushButton("↓ 下移");
    m_delBtn = new QPushButton("删除");
    m_exportBtn = new QPushButton("导出PDF");
    m_exportBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                               "padding: 8px 16px; border-radius: 4px; font-weight: bold; }");

    btnRow->addWidget(m_upBtn);
    btnRow->addWidget(m_downBtn);
    btnRow->addWidget(m_delBtn);
    btnRow->addStretch();
    btnRow->addWidget(m_exportBtn);
    rightLayout->addLayout(btnRow);

    mainLayout->addWidget(rightPanel, 1);

    // ─── Connections ─────────────────────────────────────────
    connect(m_addInput, &QLineEdit::returnPressed,
            this, &RecommendationWidget::onCollegeNameEntered);
    connect(m_majorPicker, &QTableView::clicked, this, [this](const QModelIndex& idx) {
        onMajorPicked(idx.row());
    });
    connect(m_addBtn, &QPushButton::clicked, this, &RecommendationWidget::addVolunteer);
    connect(m_upBtn, &QPushButton::clicked, this, &RecommendationWidget::moveUp);
    connect(m_downBtn, &QPushButton::clicked, this, &RecommendationWidget::moveDown);
    connect(m_delBtn, &QPushButton::clicked, this, &RecommendationWidget::deleteSelected);
    connect(m_exportBtn, &QPushButton::clicked, this, &RecommendationWidget::exportPdf);
}

// ─── Fetch majors ──────────────────────────────────────────
void RecommendationWidget::onCollegeNameEntered() {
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

    // Find the latest year
    int latestYear = 0;
    for (const auto& r : records) {
        if (r.year > latestYear) latestYear = r.year;
    }
    m_latestCollegeYear = latestYear;

    QSet<QString> seen;
    struct Maj { QString code, name, subject; };
    QVector<Maj> majors;

    for (const auto& r : records) {
        if (r.majorName.isEmpty()) continue;
        if (r.year != latestYear) continue;  // only latest year
        QString key = QString("%1|%2|%3")
            .arg(r.majorGroupCode, r.majorName, r.subjectGroup);
        if (seen.contains(key)) continue;
        seen.insert(key);
        majors.append({r.majorGroupCode, r.majorName, r.subjectGroup});
    }

    std::sort(majors.begin(), majors.end(),
        [](const Maj& a, const Maj& b) { return a.code < b.code; });

    m_pickerModel->removeRows(0, m_pickerModel->rowCount());
    for (const auto& m : majors) {
        QList<QStandardItem*> row;
        row << new QStandardItem(m.code.isEmpty() ? "-" : m.code)
            << new QStandardItem(m.name)
            << new QStandardItem(m.subject);
        m_pickerModel->appendRow(row);
    }
}

// ─── Track selected major ───────────────────────────────────
void RecommendationWidget::onMajorPicked(int row) {
    if (row < 0 || row >= m_pickerModel->rowCount()) return;
    QString code = m_pickerModel->item(row, 0)->text();
    QString name = m_pickerModel->item(row, 1)->text();
    m_pickerModel->item(row, 0)->setData(code, Qt::UserRole);
    m_pickerModel->item(row, 1)->setData(name, Qt::UserRole);
    m_addBtn->setEnabled(true);
    m_addBtn->setText(QString("添加: %1 - %2").arg(code == "-" ? "" : code, name));
}

// ─── Add to draft ──────────────────────────────────────────
void RecommendationWidget::addVolunteer() {
    if (m_draftModel->rowCount() >= 47) {
        QMessageBox::warning(this, "提示", "最多47条志愿");
        return;
    }

    auto sel = m_majorPicker->currentIndex();
    if (!sel.isValid()) return;

    int row = sel.row();
    QString code = m_pickerModel->item(row, 0)->text();
    QString major = m_pickerModel->item(row, 1)->text();
    QString subject = m_pickerModel->item(row, 2)->text();
    QString college = m_addInput->text().trimmed();

    int seq = m_draftModel->rowCount() + 1;
    QList<QStandardItem*> items;
    items << new QStandardItem(QString::number(seq))
          << new QStandardItem(college)
          << new QStandardItem(code == "-" ? "" : code)
          << new QStandardItem(major)
          << new QStandardItem(subject)
          << new QStandardItem(QString::number(m_latestCollegeYear));
    m_draftModel->appendRow(items);

    m_countLabel->setText(QString("共 %1/47 条志愿").arg(m_draftModel->rowCount()));
}

// ─── Move up ────────────────────────────────────────────────
void RecommendationWidget::moveUp() {
    int row = m_draftTable->currentIndex().row();
    if (row <= 0) return;

    // Swap rows in the model
    for (int c = 0; c < m_draftModel->columnCount(); ++c) {
        QStandardItem* item1 = m_draftModel->takeItem(row, c);
        QStandardItem* item0 = m_draftModel->takeItem(row - 1, c);
        m_draftModel->setItem(row - 1, c, item1);
        m_draftModel->setItem(row, c, item0);
    }

    // Update sequence numbers
    if (m_draftModel->item(row - 1, 0))
        m_draftModel->item(row - 1, 0)->setText(QString::number(row));
    if (m_draftModel->item(row, 0))
        m_draftModel->item(row, 0)->setText(QString::number(row + 1));

    m_draftTable->selectRow(row - 1);
}

void RecommendationWidget::moveDown() {
    int row = m_draftTable->currentIndex().row();
    if (row < 0 || row >= m_draftModel->rowCount() - 1) return;

    for (int c = 0; c < m_draftModel->columnCount(); ++c) {
        QStandardItem* item1 = m_draftModel->takeItem(row, c);
        QStandardItem* item2 = m_draftModel->takeItem(row + 1, c);
        m_draftModel->setItem(row + 1, c, item1);
        m_draftModel->setItem(row, c, item2);
    }

    m_draftModel->item(row, 0)->setText(QString::number(row + 1));
    m_draftModel->item(row + 1, 0)->setText(QString::number(row + 2));

    m_draftTable->selectRow(row + 1);
}

void RecommendationWidget::deleteSelected() {
    int row = m_draftTable->currentIndex().row();
    if (row < 0) return;

    m_draftModel->removeRow(row);

    // Renumber
    for (int i = row; i < m_draftModel->rowCount(); ++i) {
        if (m_draftModel->item(i, 0))
            m_draftModel->item(i, 0)->setText(QString::number(i + 1));
    }

    m_countLabel->setText(QString("共 %1/47 条志愿").arg(m_draftModel->rowCount()));
}

void RecommendationWidget::exportPdf() {
    if (m_draftModel->rowCount() == 0) {
        QMessageBox::warning(this, "提示", "志愿草稿为空");
        return;
    }

    QString path = QFileDialog::getSaveFileName(
        this, "导出志愿草稿", "志愿草稿.pdf", "PDF (*.pdf)");
    if (path.isEmpty()) return;

    // Build HTML - large font for PDF readability
    QString html = "<html><head><meta charset='utf-8'><style>";
    html += "body { font-family: 'Microsoft YaHei', sans-serif; padding: 30px; "
            "font-size: 18px; }";
    html += "h1 { text-align: center; color: #2c3e50; font-size: 28px; }";
    html += "table { width: 100%; border-collapse: collapse; margin-top: 15px; "
            "font-size: 18px; }";
    html += "th { background: #3377cc; color: white; padding: 14px 10px; "
            "font-size: 18px; text-align: left; }";
    html += "td { padding: 12px 10px; border-bottom: 1px solid #ccc; "
            "font-size: 18px; }";
    html += "tr:nth-child(even) { background: #f8f9fa; }";
    html += ".footer { text-align: center; color: #999; margin-top: 30px; font-size: 14px; }";
    html += "</style></head><body>";

    html += "<h1>高考志愿草稿</h1>";
    html += "<p style='text-align:center;color:#888;font-size:16px;'>"
            + QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm") + "</p>";

    html += "<table><tr><th>序号</th><th>院校名称</th><th>专业组代码</th>"
            "<th>专业名称</th><th>选科</th><th>年份</th></tr>";

    for (int i = 0; i < m_draftModel->rowCount(); ++i) {
        html += "<tr>";
        for (int c = 0; c < m_draftModel->columnCount(); ++c) {
            QString val = m_draftModel->item(i, c)
                ? m_draftModel->item(i, c)->text() : "-";
            html += "<td>" + val + "</td>";
        }
        html += "</tr>";
    }
    html += "</table>";

    html += "<div class='footer'>由 高考志愿规划师助手 生成</div>";
    html += "</body></html>";

    // Render to PDF
    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setResolution(300);
    writer.setCreator("高考志愿规划师助手");
    writer.setTitle("志愿草稿");

    QTextDocument doc;
    doc.setHtml(html);
    doc.setPageSize(QSizeF(writer.width(), writer.height()));
    doc.print(&writer);

    QMessageBox::information(this, "完成", "志愿草稿已导出:\n" + path);
}
