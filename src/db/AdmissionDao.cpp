#include "db/AdmissionDao.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

AdmissionDao::AdmissionDao(QSqlDatabase& db) : m_db(db) {}

QVector<AdmissionRecord> AdmissionDao::findByCollege(int collegeId) {
    QVector<AdmissionRecord> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, college_id, year, province, batch, subject_group, secondary_subject, major_group_code, "
                  "major_name, min_score, min_rank, avg_score, avg_rank, max_score, "
                  "enrollment_quota FROM admission_records "
                  "WHERE college_id = ? ORDER BY year DESC, batch, subject_group");
    query.addBindValue(collegeId);

    if (query.exec()) {
        while (query.next())
            result.append(rowToRecord(query));
    }
    return result;
}

QVector<AdmissionRecord> AdmissionDao::findByCollegeAndYear(int collegeId, int year) {
    QVector<AdmissionRecord> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, college_id, year, province, batch, subject_group, secondary_subject, major_group_code, "
                  "major_name, min_score, min_rank, avg_score, avg_rank, max_score, "
                  "enrollment_quota FROM admission_records "
                  "WHERE college_id = ? AND year = ? ORDER BY batch, subject_group");
    query.addBindValue(collegeId);
    query.addBindValue(year);

    if (query.exec()) {
        while (query.next())
            result.append(rowToRecord(query));
    }
    return result;
}

QVector<AdmissionRecord> AdmissionDao::findByCollegeYearSubject(
    int collegeId, int year, const QString& subjectGroup)
{
    QVector<AdmissionRecord> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, college_id, year, province, batch, subject_group, secondary_subject, major_group_code, "
                  "major_name, min_score, min_rank, avg_score, avg_rank, max_score, "
                  "enrollment_quota FROM admission_records "
                  "WHERE college_id = ? AND year = ? AND subject_group = ? "
                  "ORDER BY batch");
    query.addBindValue(collegeId);
    query.addBindValue(year);
    query.addBindValue(subjectGroup);

    if (query.exec()) {
        while (query.next())
            result.append(rowToRecord(query));
    }
    return result;
}

QVector<AdmissionRecord> AdmissionDao::findOverallByCollege(int collegeId) {
    QVector<AdmissionRecord> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, college_id, year, province, batch, subject_group, secondary_subject, major_group_code, "
                  "major_name, min_score, min_rank, avg_score, avg_rank, max_score, "
                  "enrollment_quota FROM admission_records "
                  "WHERE college_id = ? AND (major_name IS NULL OR major_name = '') "
                  "ORDER BY year DESC, batch, subject_group");
    query.addBindValue(collegeId);

    if (query.exec()) {
        while (query.next())
            result.append(rowToRecord(query));
    }
    return result;
}

QVector<AdmissionRecord> AdmissionDao::findLatestByColleges(
    const QVector<int>& collegeIds, const QString& subjectGroup)
{
    if (collegeIds.isEmpty())
        return {};

    // Get the max year for each college, then fetch those records
    QVector<AdmissionRecord> result;

    // Build IN clause
    QStringList placeholders;
    for (int i = 0; i < collegeIds.size(); ++i)
        placeholders << "?";
    QString inClause = placeholders.join(",");

    QString sql = QString(
        "SELECT a.id, a.college_id, a.year, a.province, a.batch, a.subject_group, "
        "a.major_name, a.min_score, a.min_rank, a.avg_score, a.avg_rank, a.max_score, "
        "a.enrollment_quota FROM admission_records a "
        "INNER JOIN ("
        "  SELECT college_id, MAX(year) AS max_year "
        "  FROM admission_records "
        "  WHERE college_id IN (%1) "
        "  GROUP BY college_id"
        ") b ON a.college_id = b.college_id AND a.year = b.max_year "
        "WHERE a.major_name IS NULL OR a.major_name = '' "
        "ORDER BY a.college_id"
    ).arg(inClause);

    QSqlQuery query(m_db);
    query.prepare(sql);
    for (int id : collegeIds)
        query.addBindValue(id);

    if (query.exec()) {
        while (query.next())
            result.append(rowToRecord(query));
    }
    return result;
}

bool AdmissionDao::insert(AdmissionRecord& record) {
    QSqlQuery query(m_db);
    query.prepare("INSERT OR REPLACE INTO admission_records "
                  "(college_id, year, province, batch, subject_group, secondary_subject, major_group_code, major_name, "
                  "min_score, min_rank, avg_score, avg_rank, max_score, enrollment_quota) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(record.collegeId);
    query.addBindValue(record.year);
    query.addBindValue(record.province);
    query.addBindValue(record.batch);
    query.addBindValue(record.subjectGroup);
    query.addBindValue(record.secondarySubject);
    query.addBindValue(record.majorGroupCode);
    query.addBindValue(record.majorName);
    query.addBindValue(record.minScore);
    query.addBindValue(record.minRank);
    query.addBindValue(record.avgScore);
    query.addBindValue(record.avgRank);
    query.addBindValue(record.maxScore);
    query.addBindValue(record.enrollmentQuota);

    if (!query.exec()) {
        qWarning() << "AdmissionDao::insert failed:" << query.lastError().text();
        return false;
    }
    record.id = query.lastInsertId().toInt();
    return true;
}

bool AdmissionDao::insertBatch(QVector<AdmissionRecord>& records) {
    QSqlDatabase& db = m_db;
    db.transaction();
    for (auto& r : records) {
        if (!insert(r)) {
            db.rollback();
            return false;
        }
    }
    return db.commit();
}

bool AdmissionDao::remove(int id) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM admission_records WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

bool AdmissionDao::removeByCollege(int collegeId) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM admission_records WHERE college_id = ?");
    query.addBindValue(collegeId);
    return query.exec();
}

int AdmissionDao::minYear() {
    QSqlQuery query(m_db);
    query.exec("SELECT MIN(year) FROM admission_records");
    if (query.next())
        return query.value(0).toInt();
    return 0;
}

int AdmissionDao::maxYear() {
    QSqlQuery query(m_db);
    query.exec("SELECT MAX(year) FROM admission_records");
    if (query.next())
        return query.value(0).toInt();
    return 0;
}

AdmissionRecord AdmissionDao::rowToRecord(const QSqlQuery& query) const {
    AdmissionRecord r;
    r.id               = query.value(0).toInt();
    r.collegeId        = query.value(1).toInt();
    r.year             = query.value(2).toInt();
    r.province         = query.value(3).toString();
    r.batch            = query.value(4).toString();
    r.subjectGroup     = query.value(5).toString();
    r.secondarySubject = query.value(6).toString();
    r.majorGroupCode   = query.value(7).toString();
    r.majorName        = query.value(8).toString();
    r.minScore         = query.value(9).toDouble();
    r.minRank          = query.value(10).toInt();
    r.avgScore         = query.value(11).toDouble();
    r.avgRank          = query.value(12).toInt();
    r.maxScore         = query.value(13).toDouble();
    r.enrollmentQuota  = query.value(14).toInt();
    return r;
}
