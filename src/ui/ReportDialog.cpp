#include "ui/ReportDialog.h"
#include "app/Application.h"
#include "db/CollegeDao.h"
#include "services/ReportService.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QLabel>
#include <QHeaderView>

ReportDialog::ReportDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUi();
    setWindowTitle("报告生成");
    resize(650, 550);
}

void ReportDialog::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(16);

    auto* title = new QLabel("📄 生成分析报告");
    title->setStyleSheet("font-size: 18px; font-weight: bold;");
    mainLayout->addWidget(title);

    // ─── College selection ───────────────────────────────────
    auto* selectGroup = new QGroupBox("选择院校");
    auto* selectLayout = new QVBoxLayout(selectGroup);

    auto* addRow = new QHBoxLayout;
    m_collegeInput = new QLineEdit;
    m_collegeInput->setPlaceholderText("输入院校名称，点击添加");
    auto* addBtn = new QPushButton("添加");
    addBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                          "padding: 8px 16px; border-radius: 4px; }");
    addRow->addWidget(m_collegeInput);
    addRow->addWidget(addBtn);
    selectLayout->addLayout(addRow);

    m_collegeModel = new QStandardItemModel;
    m_collegeModel->setHorizontalHeaderLabels({"院校名称"});
    m_collegeTable = new QTableView;
    m_collegeTable->setModel(m_collegeModel);
    m_collegeTable->setMaximumHeight(150);
    m_collegeTable->verticalHeader()->setVisible(false);
    m_collegeTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    selectLayout->addWidget(m_collegeTable);

    mainLayout->addWidget(selectGroup);

    // ─── Report options ──────────────────────────────────────
    auto* optionsGroup = new QGroupBox("报告选项");
    auto* optionsLayout = new QFormLayout(optionsGroup);

    m_reportType = new QComboBox;
    m_reportType->addItems({"院校分析报告", "对比分析报告", "推荐结果报告"});
    optionsLayout->addRow("报告类型:", m_reportType);

    m_yearCombo = new QComboBox;
    m_yearCombo->addItem("全部年份");
    for (int y = Constants::MAX_YEAR; y >= Constants::MIN_YEAR; --y)
        m_yearCombo->addItem(QString::number(y));
    optionsLayout->addRow("数据年份:", m_yearCombo);

    mainLayout->addWidget(optionsGroup);

    // ─── Output ──────────────────────────────────────────────
    auto* outputGroup = new QGroupBox("输出设置");
    auto* outputLayout = new QHBoxLayout(outputGroup);
    m_outputPath = new QLineEdit;
    m_outputPath->setReadOnly(true);
    m_outputPath->setPlaceholderText("选择输出路径...");
    auto* browseBtn = new QPushButton("浏览...");
    outputLayout->addWidget(m_outputPath);
    outputLayout->addWidget(browseBtn);
    mainLayout->addWidget(outputGroup);

    // ─── Actions ─────────────────────────────────────────────
    auto* btnLayout = new QHBoxLayout;
    auto* generateBtn = new QPushButton("生成报告");
    generateBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; "
                               "padding: 10px 30px; border-radius: 6px; font-weight: bold; }");
    auto* closeBtn = new QPushButton("关闭");
    btnLayout->addStretch();
    btnLayout->addWidget(generateBtn);
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);

    // ─── Connections ─────────────────────────────────────────
    connect(addBtn, &QPushButton::clicked, this, &ReportDialog::addCollegeToReport);
    connect(m_collegeInput, &QLineEdit::returnPressed, this, &ReportDialog::addCollegeToReport);
    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getSaveFileName(
            this, "保存报告", "college_report.pdf", "PDF 文件 (*.pdf)");
        if (!path.isEmpty())
            m_outputPath->setText(path);
    });
    connect(generateBtn, &QPushButton::clicked, this, &ReportDialog::generateReport);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void ReportDialog::addCollegeToReport() {
    QString name = m_collegeInput->text().trimmed();
    if (name.isEmpty()) return;

    // Check duplicates
    for (int i = 0; i < m_collegeModel->rowCount(); ++i) {
        if (m_collegeModel->item(i, 0)->text() == name) return;
    }

    QList<QStandardItem*> row;
    row << new QStandardItem(name);
    m_collegeModel->appendRow(row);
    m_collegeInput->clear();
}

void ReportDialog::generateReport() {
    if (m_collegeModel->rowCount() == 0) {
        QMessageBox::warning(this, "提示", "请至少添加一所院校");
        return;
    }
    if (m_outputPath->text().isEmpty()) {
        QMessageBox::warning(this, "提示", "请选择输出路径");
        return;
    }

    QStringList collegeNames;
    for (int i = 0; i < m_collegeModel->rowCount(); ++i) {
        collegeNames << m_collegeModel->item(i, 0)->text();
    }

    ReportService svc(Application::instance().database());
    bool success = svc.generatePdfReport(
        m_outputPath->text(),
        collegeNames,
        m_reportType->currentText(),
        m_yearCombo->currentIndex() > 0 ? m_yearCombo->currentText().toInt() : -1);

    if (success) {
        QMessageBox::information(this, "成功", "报告已生成:\n" + m_outputPath->text());
        accept();
    } else {
        QMessageBox::critical(this, "错误", svc.lastError());
    }
}
