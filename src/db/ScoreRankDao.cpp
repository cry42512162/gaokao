#include "db/ScoreRankDao.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

ScoreRankDao::ScoreRankDao(QSqlDatabase& db) : m_db(db) {}

QVector<ScoreRank> ScoreRankDao::findByYearSubject(
    const QString& province, int year, const QString& subjectGroup)
{
    QVector<ScoreRank> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, province, year, subject_group, score, segment_count, cumulative_rank "
                  "FROM score_rank_mapping "
                  "WHERE province = ? AND year = ? AND subject_group = ? "
                  "ORDER BY score DESC");
    query.addBindValue(province);
    query.addBindValue(year);
    query.addBindValue(subjectGroup);

    if (query.exec()) {
        while (query.next())
            result.append(rowToScoreRank(query));
    }
    return result;
}

std::optional<ScoreRank> ScoreRankDao::findByScore(
    const QString& province, int year, const QString& subjectGroup, int score)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT id, province, year, subject_group, score, segment_count, cumulative_rank "
                  "FROM score_rank_mapping "
                  "WHERE province = ? AND year = ? AND subject_group = ? AND score = ?");
    query.addBindValue(province);
    query.addBindValue(year);
    query.addBindValue(subjectGroup);
    query.addBindValue(score);

    if (query.exec() && query.next())
        return rowToScoreRank(query);
    return std::nullopt;
}

std::optional<ScoreRank> ScoreRankDao::findClosestByScore(
    const QString& province, int year, const QString& subjectGroup, int score)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT id, province, year, subject_group, score, segment_count, cumulative_rank "
                  "FROM score_rank_mapping "
                  "WHERE province = ? AND year = ? AND subject_group = ? "
                  "ORDER BY ABS(score - ?) ASC LIMIT 1");
    query.addBindValue(province);
    query.addBindValue(year);
    query.addBindValue(subjectGroup);
    query.addBindValue(score);

    if (query.exec() && query.next())
        return rowToScoreRank(query);
    return std::nullopt;
}

std::optional<ScoreRank> ScoreRankDao::findClosestByRank(
    const QString& province, int year, const QString& subjectGroup, int rank)
{
    // Find the entry whose cumulative_rank is closest to the given rank
    QSqlQuery query(m_db);
    query.prepare("SELECT id, province, year, subject_group, score, segment_count, cumulative_rank "
                  "FROM score_rank_mapping "
                  "WHERE province = ? AND year = ? AND subject_group = ? "
                  "ORDER BY ABS(cumulative_rank - ?) ASC LIMIT 1");
    query.addBindValue(province);
    query.addBindValue(year);
    query.addBindValue(subjectGroup);
    query.addBindValue(rank);

    if (query.exec() && query.next())
        return rowToScoreRank(query);
    return std::nullopt;
}

bool ScoreRankDao::insert(ScoreRank& record) {
    QSqlQuery query(m_db);
    query.prepare("INSERT OR REPLACE INTO score_rank_mapping "
                  "(province, year, subject_group, score, segment_count, cumulative_rank) "
                  "VALUES (?, ?, ?, ?, ?, ?)");
    query.addBindValue(record.province);
    query.addBindValue(record.year);
    query.addBindValue(record.subjectGroup);
    query.addBindValue(record.score);
    query.addBindValue(record.segmentCount);
    query.addBindValue(record.cumulativeRank);

    if (!query.exec()) {
        qWarning() << "ScoreRankDao::insert failed:" << query.lastError().text();
        return false;
    }
    record.id = query.lastInsertId().toInt();
    return true;
}

bool ScoreRankDao::insertBatch(QVector<ScoreRank>& records) {
    m_db.transaction();
    for (auto& r : records) {
        if (!insert(r)) {
            m_db.rollback();
            return false;
        }
    }
    return m_db.commit();
}

bool ScoreRankDao::removeByYearProvince(int year, const QString& province) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM score_rank_mapping WHERE year = ? AND province = ?");
    query.addBindValue(year);
    query.addBindValue(province);
    return query.exec();
}

bool ScoreRankDao::hasDataForYear(int year, const QString& province) {
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM score_rank_mapping "
                  "WHERE year = ? AND province = ?");
    query.addBindValue(year);
    query.addBindValue(province);
    if (query.exec() && query.next())
        return query.value(0).toInt() > 0;
    return false;
}

ScoreRank ScoreRankDao::rowToScoreRank(const QSqlQuery& query) const {
    ScoreRank s;
    s.id             = query.value(0).toInt();
    s.province       = query.value(1).toString();
    s.year           = query.value(2).toInt();
    s.subjectGroup   = query.value(3).toString();
    s.score          = query.value(4).toInt();
    s.segmentCount   = query.value(5).toInt();
    s.cumulativeRank = query.value(6).toInt();
    return s;
}
