#include "services/RankConversionService.h"
#include "db/ScoreRankDao.h"

RankConversionService::RankConversionService(QSqlDatabase& db) : m_db(db) {}

std::optional<ScoreRank> RankConversionService::scoreToRank(
    const QString& province, int year, const QString& subjectGroup, int score)
{
    ScoreRankDao dao(m_db);
    return dao.findByScore(province, year, subjectGroup, score);
}

std::optional<ScoreRank> RankConversionService::rankToScore(
    const QString& province, int year, const QString& subjectGroup, int rank)
{
    ScoreRankDao dao(m_db);
    return dao.findClosestByRank(province, year, subjectGroup, rank);
}

std::optional<EquivalentScore> RankConversionService::convertScoreAcrossYears(
    const QString& province, int score, int fromYear, int toYear,
    const QString& subjectGroup)
{
    ScoreRankDao dao(m_db);

    // Step 1: Find rank for source score in source year
    // Try exact match first, then fall back to closest score
    auto sourceRank = dao.findByScore(province, fromYear, subjectGroup, score);
    if (!sourceRank.has_value()) {
        sourceRank = dao.findClosestByScore(province, fromYear, subjectGroup, score);
        if (!sourceRank.has_value())
            return std::nullopt;
    }

    int actualRank = sourceRank->cumulativeRank;

    // Step 2: Get target year's rank boundaries
    auto targetMin = dao.findClosestByRank(province, toYear, subjectGroup, 1);
    auto targetMax = dao.findClosestByRank(province, toYear, subjectGroup, 999999);
    int targetMinRank = targetMin.has_value() ? targetMin->cumulativeRank : 0;
    int targetMaxRank = targetMax.has_value() ? targetMax->cumulativeRank : 0;

    // Step 3: Find closest score in target year
    QString boundaryNote;
    bool extrapolated = false;

    if (targetMinRank > 0 && actualRank < targetMinRank) {
        // Source rank is higher (smaller number) than any rank in target year
        // → use target year's highest score as equivalent
        extrapolated = true;
        boundaryNote = QString("源位次(%1)高于目标年最高位次(%2)，已取目标年最高分")
                           .arg(actualRank).arg(targetMinRank);
    }

    if (targetMaxRank > 0 && actualRank > targetMaxRank) {
        // Source rank is lower (larger number) than any rank in target year
        // → use target year's lowest score as equivalent
        extrapolated = true;
        boundaryNote = QString("源位次(%1)低于目标年最低排位(%2)，已取目标年最低分")
                           .arg(actualRank).arg(targetMaxRank);
    }

    auto targetRank = dao.findClosestByRank(province, toYear, subjectGroup, actualRank);
    if (!targetRank.has_value())
        return std::nullopt;

    EquivalentScore result;
    result.sourceScore = score;
    result.matchedScore = sourceRank->score;
    result.sourceRank = actualRank;
    result.equivalentScore = targetRank->score;
    result.equivalentRank = targetRank->cumulativeRank;
    result.targetYear = toYear;
    result.subjectGroup = subjectGroup;
    result.rankExtrapolated = extrapolated;
    result.boundaryNote = boundaryNote;
    return result;
}

bool RankConversionService::hasData(const QString& province, int year) {
    ScoreRankDao dao(m_db);
    return dao.hasDataForYear(year, province);
}
