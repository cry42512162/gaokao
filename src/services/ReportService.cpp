#include "services/ReportService.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "utils/Constants.h"

#include <QFile>
#include <QTextStream>
#include <QPdfWriter>
#include <QPainter>
#include <QTextDocument>
#include <QDateTime>
#include <QDebug>

ReportService::ReportService(QSqlDatabase& db) : m_db(db) {}

bool ReportService::generatePdfReport(const QString& outputPath,
                                       const QStringList& collegeNames,
                                       const QString& reportType,
                                       int year) {
    CollegeDao collegeDao(m_db);
    AdmissionDao admissionDao(m_db);

    // Build HTML content
    QString html = buildHtmlReport(collegeNames, reportType, year);

    // Generate PDF via QTextDocument + QPdfWriter
    QPdfWriter writer(outputPath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setResolution(300);
    writer.setCreator(Constants::APP_NAME);
    writer.setTitle(reportType);

    QTextDocument doc;
    doc.setHtml(html);
    doc.setPageSize(QSizeF(writer.width(), writer.height()));

    // Render to PDF
    doc.print(&writer);

    m_lastError.clear();
    return true;
}

QString ReportService::buildHtmlReport(const QStringList& collegeNames,
                                        const QString& reportType,
                                        int year) {
    CollegeDao collegeDao(m_db);
    AdmissionDao admissionDao(m_db);

    QString html;
    html += "<html><head><meta charset='utf-8'><style>";
    html += "body { font-family: 'Microsoft YaHei', SimHei, sans-serif; }";
    html += "h1 { color: #2c3e50; text-align: center; }";
    html += "h2 { color: #3377cc; border-bottom: 2px solid #3377cc; }";
    html += "table { width: 100%; border-collapse: collapse; margin: 10px 0; }";
    html += "th { background: #3377cc; color: white; padding: 8px; text-align: left; }";
    html += "td { padding: 6px 8px; border-bottom: 1px solid #eee; }";
    html += ".tag { display: inline-block; padding: 2px 6px; border-radius: 3px; "
            "font-size: 11px; margin: 0 2px; }";
    html += ".tag-985 { background: #e74c3c; color: white; }";
    html += ".tag-211 { background: #f39c12; color: white; }";
    html += ".footer { text-align: center; color: #999; margin-top: 30px; font-size: 11px; }";
    html += "</style></head><body>";

    html += QString("<h1>%1</h1>").arg(reportType);
    html += QString("<p style='text-align:center;color:#888;'>生成时间: %1</p>")
                .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));

    for (const QString& name : collegeNames) {
        auto collegeOpt = collegeDao.findByName(name);
        if (!collegeOpt.has_value()) {
            // search by keyword
            auto results = collegeDao.search(name);
            if (results.isEmpty()) continue;
            collegeOpt = results.first();
        }

        const College& c = *collegeOpt;
        html += QString("<h2>%1</h2>").arg(c.name);

        // Basic info
        html += "<p>";
        html += QString("<b>所在地:</b> %1 | ").arg(c.location);
        html += QString("<b>类型:</b> %1 | ").arg(c.type);
        html += QString("<b>层次:</b> %1 | ").arg(c.category);
        if (c.is985) html += "<span class='tag tag-985'>985</span> ";
        if (c.is211) html += "<span class='tag tag-211'>211</span> ";
        if (c.isDoubleFirstClass) html += "<span class='tag tag-211'>双一流</span> ";
        html += "</p>";

        // Admission table
        html += "<table><tr><th>年份</th><th>批次</th><th>选科</th>"
                "<th>最低分</th><th>最低位次</th><th>平均分</th><th>平均位次</th>"
                "<th>招生计划</th></tr>";

        auto records = admissionDao.findOverallByCollege(c.id);
        for (const auto& r : records) {
            if (year > 0 && r.year != year) continue;
            html += "<tr>";
            html += QString("<td>%1</td>").arg(r.year);
            html += QString("<td>%1</td>").arg(r.batch);
            html += QString("<td>%1</td>").arg(r.subjectGroup);
            html += QString("<td>%1</td>").arg(r.minScore);
            html += QString("<td>%1</td>").arg(r.minRank);
            html += QString("<td>%1</td>").arg(r.avgScore);
            html += QString("<td>%1</td>").arg(r.avgRank);
            html += QString("<td>%1</td>").arg(r.enrollmentQuota);
            html += "</tr>";
        }
        html += "</table>";
    }

    html += "<div class='footer'>";
    html += QString("本报告由 %1 v%2 生成").arg(Constants::APP_NAME, Constants::APP_VERSION);
    html += "</div></body></html>";

    return html;
}
