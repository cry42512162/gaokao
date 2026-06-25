#pragma once

#include "models/AdmissionRecord.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class AdmissionDao {
public:
    explicit AdmissionDao(QSqlDatabase& db);

    QVector<AdmissionRecord> findByCollege(int collegeId);
    QVector<AdmissionRecord> findByCollegeAndYear(int collegeId, int year);
    QVector<AdmissionRecord> findByCollegeYearSubject(int collegeId, int year,
                                                       const QString& subjectGroup);

    // Get overall (non-major-specific) records
    QVector<AdmissionRecord> findOverallByCollege(int collegeId);

    // Get latest year records for a set of colleges
    QVector<AdmissionRecord> findLatestByColleges(const QVector<int>& collegeIds,
                                                    const QString& subjectGroup = {});

    bool insert(AdmissionRecord& record);
    bool insertBatch(QVector<AdmissionRecord>& records);
    bool remove(int id);
    bool removeByCollege(int collegeId);

    // Stats
    int minYear();
    int maxYear();

private:
    AdmissionRecord rowToRecord(const class QSqlQuery& query) const;
    QSqlDatabase& m_db;
};
