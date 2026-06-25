#pragma once

#include "models/ScoreRank.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class ScoreRankDao {
public:
    explicit ScoreRankDao(QSqlDatabase& db);

    // Get all score-rank mappings for a given year and subject
    QVector<ScoreRank> findByYearSubject(const QString& province,
                                          int year,
                                          const QString& subjectGroup);

    // Exact lookup: score → rank
    std::optional<ScoreRank> findByScore(const QString& province,
                                          int year,
                                          const QString& subjectGroup,
                                          int score);

    // Nearest-score lookup (fallback when exact score missing)
    std::optional<ScoreRank> findClosestByScore(const QString& province,
                                                 int year,
                                                 const QString& subjectGroup,
                                                 int score);

    // Find closest score for a given rank (for reverse lookup)
    std::optional<ScoreRank> findClosestByRank(const QString& province,
                                                int year,
                                                const QString& subjectGroup,
                                                int rank);

    bool insert(ScoreRank& record);
    bool insertBatch(QVector<ScoreRank>& records);
    bool removeByYearProvince(int year, const QString& province);

    bool hasDataForYear(int year, const QString& province);

private:
    ScoreRank rowToScoreRank(const class QSqlQuery& query) const;
    QSqlDatabase& m_db;
};
