#include "db/FavoriteDao.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

FavoriteDao::FavoriteDao(QSqlDatabase& db) : m_db(db) {}

QVector<int> FavoriteDao::getFavoriteCollegeIds(int userId) {
    QVector<int> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT college_id FROM user_favorites WHERE user_id = ?");
    query.addBindValue(userId);
    if (query.exec()) {
        while (query.next())
            result.append(query.value(0).toInt());
    }
    return result;
}

bool FavoriteDao::isFavorite(int userId, int collegeId) {
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM user_favorites WHERE user_id = ? AND college_id = ?");
    query.addBindValue(userId);
    query.addBindValue(collegeId);
    if (query.exec() && query.next())
        return query.value(0).toInt() > 0;
    return false;
}

bool FavoriteDao::addFavorite(int userId, int collegeId) {
    QSqlQuery query(m_db);
    query.prepare("INSERT OR IGNORE INTO user_favorites (user_id, college_id) VALUES (?, ?)");
    query.addBindValue(userId);
    query.addBindValue(collegeId);
    if (!query.exec()) {
        qWarning() << "FavoriteDao::addFavorite failed:" << query.lastError().text();
        return false;
    }
    return true;
}

bool FavoriteDao::removeFavorite(int userId, int collegeId) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM user_favorites WHERE user_id = ? AND college_id = ?");
    query.addBindValue(userId);
    query.addBindValue(collegeId);
    return query.exec();
}
