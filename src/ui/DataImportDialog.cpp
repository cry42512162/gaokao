#include "ui/DataImportDialog.h"
#include "app/Application.h"
#include "import/ExcelImporter.h"
#include "import/PdfImporter.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QGroupBox>
#include <QMessageBox>
#include <QLabel>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTemporaryFile>
#include <QRegularExpression>

DataImportDialog::DataImportDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUi();
    setWindowTitle("数据导入");
    resize(600, 500);
}

void DataImportDialog::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(24, 24, 24, 24);

    auto* title = new QLabel("📥 导入数据");
    title->setStyleSheet("font-size: 18px; font-weight: bold;");
    mainLayout->addWidget(title);

    // ─── File selection ──────────────────────────────────────
    auto* fileGroup = new QGroupBox("选择文件");
    auto* fileLayout = new QHBoxLayout(fileGroup);
    m_filePath = new QLineEdit;
    m_filePath->setPlaceholderText("选择PDF或表格文件 (.pdf, .csv, .tsv, .txt)...");
    m_filePath->setReadOnly(true);
    auto* browseBtn = new QPushButton("浏览...");
    fileLayout->addWidget(m_filePath);
    fileLayout->addWidget(browseBtn);
    mainLayout->addWidget(fileGroup);

    // ─── Import options ──────────────────────────────────────
    auto* optionsGroup = new QGroupBox("导入选项");
    auto* optionsLayout = new QFormLayout(optionsGroup);

    m_importType = new QComboBox;
    m_importType->addItems({"录取数据", "一分一段表"});
    optionsLayout->addRow("数据类型:", m_importType);

    m_yearCombo = new QComboBox;
    for (int y = Constants::MAX_YEAR; y >= Constants::MIN_YEAR; --y)
        m_yearCombo->addItem(QString::number(y));
    optionsLayout->addRow("年份:", m_yearCombo);

    m_subjectCombo = new QComboBox;
    m_subjectCombo->addItems(Constants::subjectGroups());
    optionsLayout->addRow("选科类别:", m_subjectCombo);

    mainLayout->addWidget(optionsGroup);

    // ─── Preview / log ───────────────────────────────────────
    m_previewLog = new QTextEdit;
    m_previewLog->setReadOnly(true);
    m_previewLog->setMaximumHeight(150);
    m_previewLog->setStyleSheet("QTextEdit { background: #2c3e50; color: #ecf0f1; "
                                 "font-family: Consolas, monospace; font-size: 12px; }");
    mainLayout->addWidget(m_previewLog);

    // ─── Progress ────────────────────────────────────────────
    m_progress = new QProgressBar;
    m_progress->setVisible(false);
    mainLayout->addWidget(m_progress);

    // ─── Buttons ─────────────────────────────────────────────
    auto* btnLayout = new QHBoxLayout;
    auto* importBtn = new QPushButton("开始导入");
    importBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; "
                             "padding: 10px 30px; border-radius: 6px; font-weight: bold; }");
    auto* cancelBtn = new QPushButton("关闭");
    btnLayout->addStretch();
    btnLayout->addWidget(importBtn);
    btnLayout->addWidget(cancelBtn);
    mainLayout->addLayout(btnLayout);

    // ─── Connections ─────────────────────────────────────────
    connect(browseBtn, &QPushButton::clicked, this, &DataImportDialog::browseFile);
    connect(importBtn, &QPushButton::clicked, this, &DataImportDialog::runImport);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_filePath, &QLineEdit::textChanged, this, &DataImportDialog::onFileChanged);
}

void DataImportDialog::browseFile() {
    QString path = QFileDialog::getOpenFileName(
        this, "选择数据文件", QString(),
        "所有支持格式 (*.pdf *.csv *.tsv *.txt);;PDF文件 (*.pdf);;表格文件 (*.csv *.tsv *.txt);;所有文件 (*.*)");
    if (!path.isEmpty())
        m_filePath->setText(path);
}

void DataImportDialog::runImport() {
    if (m_filePath->text().isEmpty()) {
        QMessageBox::warning(this, "提示", "请选择要导入的数据文件");
        return;
    }

    m_progress->setVisible(true);
    m_progress->setRange(0, 0); // indeterminate

    QString filePath = m_filePath->text();
    bool isPdf = filePath.endsWith(".pdf", Qt::CaseInsensitive);
    QString importType = m_importType->currentText();
    int year = m_yearCombo->currentText().toInt();
    QString subject = m_subjectCombo->currentText();

    m_previewLog->append(QString("⏳ 开始导入: %1").arg(filePath));

    bool success = false;
    QString errorMsg;

    if (isPdf) {
        PdfImporter importer(Application::instance().database());
        if (importType == "录取数据") {
            success = importer.importAdmissionData(filePath, year, "广东", subject);
        } else if (importType == "一分一段表") {
            success = importer.importScoreRankMapping(filePath, year, "广东", subject);
        }
        if (!success)
            errorMsg = importer.lastError();
    } else {
        ExcelImporter importer(Application::instance().database());
        if (importType == "录取数据") {
            success = importer.importAdmissionData(filePath);
        } else if (importType == "一分一段表") {
            success = importer.importScoreRankMapping(filePath, year, "广东", subject);
        }
        if (!success)
            errorMsg = importer.lastError();
    }

    m_progress->setVisible(false);
    if (success) {
        m_previewLog->append("✅ 导入成功！");
        accept();
    } else {
        m_previewLog->append("❌ 导入失败: " + errorMsg);
    }
}

void DataImportDialog::onFileChanged(const QString& path)
{
    if (!path.endsWith(".pdf", Qt::CaseInsensitive))
        return;

    int detected = autoDetectYear(path);
    if (detected > 0) {
        int idx = m_yearCombo->findText(QString::number(detected));
        if (idx >= 0) {
            m_yearCombo->setCurrentIndex(idx);
            m_previewLog->append(QString("📅 自动检测到年份: %1").arg(detected));
        }
    }

    // Try to detect subject group from filename
    if (path.contains("物理") || path.contains("物理类"))
        m_subjectCombo->setCurrentText("物理类");
    else if (path.contains("历史") || path.contains("历史类"))
        m_subjectCombo->setCurrentText("历史类");
}

int DataImportDialog::autoDetectYear(const QString& pdfPath)
{
    // First try to extract year from filename
    static QRegularExpression yearRx(R"(20(\d{2}))");
    auto m = yearRx.match(QFileInfo(pdfPath).fileName());
    if (m.hasMatch()) {
        int y = m.captured(1).toInt();
        return 2000 + y;
    }

    // Fallback: use pdf_extractor.exe to find years in PDF content
    QString extractor = QCoreApplication::applicationDirPath() + "/pdf_extractor.exe";
    if (!QFile::exists(extractor))
        return 0;

    QProcess proc;
    proc.start(extractor, {pdfPath, "--detect-year"});
    if (!proc.waitForStarted(5000))
        return 0;
    if (!proc.waitForFinished(15000))
        return 0;

    QJsonDocument doc = QJsonDocument::fromJson(proc.readAllStandardOutput());
    QJsonArray years = doc.object()["years"].toArray();
    if (!years.isEmpty())
        return years.first().toInt();
    return 0;
}
