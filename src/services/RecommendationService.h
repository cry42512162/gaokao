#pragma once

#include "models/College.h"
#include "models/AdmissionRecord.h"
#include <QSqlDatabase>
#include <QVector>

struct RecommendationResult {
    College college;
    AdmissionRecord record;
    QString tier;  // "冲" | "稳" | "保"
    double matchRatio;  // how close the match is (1.0 = exact)
};

class RecommendationService {
public:
    explicit RecommendationService(QSqlDatabase& db);

    /// Generate recommendations based on student score/rank
    QVector<RecommendationResult> recommend(
        int studentRank,
        const QString& subjectGroup,
        const QString& province = "广东",
        const QString& location = {},
        const QString& collegeType = {},
        const QString& batch = "本科批",
        int maxResults = 50);

    /// Classify a single record into tier based on student rank
    static QString classifyTier(int studentRank, int avgRank);

private:
    QSqlDatabase& m_db;
};
