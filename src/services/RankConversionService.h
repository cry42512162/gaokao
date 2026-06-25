#pragma once

#include "models/ScoreRank.h"
#include <QSqlDatabase>
#include <optional>

struct EquivalentScore {
    int sourceScore = 0;        // 输入的源分数
    int sourceRank = 0;         // 源分数对应的位次
    int matchedScore = 0;       // 源年份实际匹配到的分数（可能和输入不同）
    int equivalentScore = 0;    // 目标年份等效分数
    int equivalentRank = 0;     // 目标年份对应位次
    int targetYear = 0;
    QString subjectGroup;
    bool rankExtrapolated = false;  // 源位次超出目标年范围，结果为外推
    QString boundaryNote;           // 外推说明文字
};

class RankConversionService {
public:
    explicit RankConversionService(QSqlDatabase& db);

    /// Score → Rank: find cumulative rank for a given score
    std::optional<ScoreRank> scoreToRank(const QString& province,
                                          int year,
                                          const QString& subjectGroup,
                                          int score);

    /// Rank → Score: find closest score for a given rank
    std::optional<ScoreRank> rankToScore(const QString& province,
                                          int year,
                                          const QString& subjectGroup,
                                          int rank);

    /// Cross-year conversion: convert a score from one year to equivalent in another
    std::optional<EquivalentScore> convertScoreAcrossYears(
        const QString& province,
        int score, int fromYear, int toYear,
        const QString& subjectGroup);

    /// Check if data exists for a year
    bool hasData(const QString& province, int year);

private:
    QSqlDatabase& m_db;
};
