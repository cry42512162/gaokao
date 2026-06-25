#include "import/ExcelExporter.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"

#include <QFile>
#include <QTextStream>

ExcelExporter::ExcelExporter(QSqlDatabase& db) : m_db(db) {}

bool ExcelExporter::exportAdmissionData(const QString& filePath,
                                         const QStringList& collegeNames,
                                         int year,
                                         const QString& subjectGroup) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_lastError = "无法创建文件: " + filePath;
        return false;
    }

    QTextStream out(&file);
    // Write BOM for Excel compatibility
    out << QChar(0xFEFF);

    // Header
    out << "院校名称\t年份\t批次\t选科\t最低分\t最低位次\t平均分\t平均位次"
           "\t最高分\t招生计划\n";

    CollegeDao collegeDao(m_db);
    AdmissionDao admissionDao(m_db);

    for (const QString& name : collegeNames) {
        auto collegeOpt = collegeDao.findByName(name);
        if (!collegeOpt.has_value()) continue;

        auto records = admissionDao.findOverallByCollege(collegeOpt->id);
        for (const auto& r : records) {
            if (year > 0 && r.year != year) continue;
            if (!subjectGroup.isEmpty() && r.subjectGroup != subjectGroup
                && r.subjectGroup != "不限") continue;

            out << collegeOpt->name << "\t"
                << r.year << "\t"
                << r.batch << "\t"
                << r.subjectGroup << "\t"
                << r.minScore << "\t"
                << r.minRank << "\t"
                << r.avgScore << "\t"
                << r.avgRank << "\t"
                << r.maxScore << "\t"
                << r.enrollmentQuota << "\n";
        }
    }

    file.close();
    return true;
}

bool ExcelExporter::exportRecommendations(const QString& filePath,
                                           const QStringList& collegeNames) {
    // Same as exportAdmissionData but could include recommendation-specific columns
    return exportAdmissionData(filePath, collegeNames);
}
