#pragma once

#include "models/College.h"
#include "models/AdmissionRecord.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

struct CollegeDetail {
    College college;
    QVector<AdmissionRecord> records;           // All years
    QVector<AdmissionRecord> overallRecords;    // Non-major-specific only
};

class CollegeService {
public:
    explicit CollegeService(QSqlDatabase& db);

    QVector<College> search(const QString& keyword,
                            const QString& location = {},
                            const QString& type = {});

    std::optional<CollegeDetail> getDetail(int collegeId);

    /// Get overall admission records for comparison
    QVector<AdmissionRecord> getOverallRecords(int collegeId);

    /// Get colleges by IDs
    QVector<College> getByIds(const QVector<int>& ids);

    QStringList allLocations();

private:
    QSqlDatabase& m_db;
};
