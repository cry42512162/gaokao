#include "services/RecommendationService.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "utils/Constants.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <algorithm>

RecommendationService::RecommendationService(QSqlDatabase& db) : m_db(db) {}

QVector<RecommendationResult> RecommendationService::recommend(
    int studentRank,
    const QString& subjectGroup,
    const QString& province,
    const QString& location,
    const QString& collegeType,
    const QString& batch,
    int maxResults)
{
    QVector<RecommendationResult> results;

    // Get latest year's admission data within rank range
    // Query: all records within a broad rank range, then filter
    QString sql = R"(
        SELECT a.id, a.college_id, a.year, a.province, a.batch, a.subject_group,
               a.major_name, a.min_score, a.min_rank, a.avg_score, a.avg_rank,
               a.max_score, a.enrollment_quota,
               c.id, c.name, c.code, c.type, c.category, c.location,
               c.is_985, c.is_211, c.is_double_first_class, c.website, c.notes
        FROM admission_records a
        JOIN colleges c ON a.college_id = c.id
        WHERE (a.major_name IS NULL OR a.major_name = '')
          AND a.province = ?
          AND a.batch = ?
    )";

    QStringList params;
    params << province << batch;

    if (!subjectGroup.isEmpty() && subjectGroup != "不限") {
        sql += " AND (a.subject_group = ? OR a.subject_group = '不限')";
        params << subjectGroup;
    }
    if (!location.isEmpty()) {
        sql += " AND c.location = ?";
        params << location;
    }
    if (!collegeType.isEmpty()) {
        sql += " AND c.type = ?";
        params << collegeType;
    }

    // Get the latest year (subquery)
    sql += " AND a.year = (SELECT MAX(year) FROM admission_records WHERE province = ?)";
    params << province;

    // Broad rank range filter
    sql += " AND a.avg_rank > 0"
           " AND a.avg_rank BETWEEN ? AND ?";
    int lower = static_cast<int>(studentRank * 0.5);
    int upper = static_cast<int>(studentRank * 2.0);
    params << QString::number(lower) << QString::number(upper);

    sql += " ORDER BY a.avg_rank ASC LIMIT ?";
    params << QString::number(maxResults * 2);

    QSqlQuery query(m_db);
    query.prepare(sql);
    for (const auto& p : params)
        query.addBindValue(p);

    if (!query.exec()) {
        qWarning() << "RecommendationService query failed:" << query.lastError().text();
        return results;
    }

    while (query.next()) {
        College c;
        c.id                  = query.value(13).toInt();
        c.name                = query.value(14).toString();
        c.code                = query.value(15).toString();
        c.type                = query.value(16).toString();
        c.category            = query.value(17).toString();
        c.location            = query.value(18).toString();
        c.is985               = query.value(19).toBool();
        c.is211               = query.value(20).toBool();
        c.isDoubleFirstClass  = query.value(21).toBool();
        c.website             = query.value(22).toString();
        c.notes               = query.value(23).toString();

        AdmissionRecord r;
        r.id              = query.value(0).toInt();
        r.collegeId       = query.value(1).toInt();
        r.year            = query.value(2).toInt();
        r.province        = query.value(3).toString();
        r.batch           = query.value(4).toString();
        r.subjectGroup    = query.value(5).toString();
        r.majorName       = query.value(6).toString();
        r.minScore        = query.value(7).toDouble();
        r.minRank         = query.value(8).toInt();
        r.avgScore        = query.value(9).toDouble();
        r.avgRank         = query.value(10).toInt();
        r.maxScore        = query.value(11).toDouble();
        r.enrollmentQuota = query.value(12).toInt();

        RecommendationResult rec;
        rec.college = c;
        rec.record = r;
        rec.tier = classifyTier(studentRank, r.avgRank);
        rec.matchRatio = static_cast<double>(studentRank) / std::max(1, r.avgRank);
        results.append(rec);
    }

    // Sort: 冲 first, then 稳, then 保
    std::sort(results.begin(), results.end(),
              [](const RecommendationResult& a, const RecommendationResult& b) {
                  // Tier order: 冲=0, 稳=1, 保=2
                  auto tierOrder = [](const QString& t) {
                      if (t == "冲") return 0;
                      if (t == "稳") return 1;
                      return 2;
                  };
                  return tierOrder(a.tier) < tierOrder(b.tier);
              });

    if (results.size() > maxResults)
        results.resize(maxResults);

    return results;
}

QString RecommendationService::classifyTier(int studentRank, int avgRank) {
    if (avgRank <= 0) return "保";
    double ratio = static_cast<double>(studentRank) / avgRank;
    if (ratio < Constants::REACH_THRESHOLD)
        return "冲";
    else if (ratio <= Constants::SAFETY_THRESHOLD)
        return "稳";
    else
        return "保";
}
