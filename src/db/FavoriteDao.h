#pragma once

#include <QSqlDatabase>
#include <QVector>

class FavoriteDao {
public:
    explicit FavoriteDao(QSqlDatabase& db);

    QVector<int> getFavoriteCollegeIds(int userId);
    bool isFavorite(int userId, int collegeId);
    bool addFavorite(int userId, int collegeId);
    bool removeFavorite(int userId, int collegeId);

private:
    QSqlDatabase& m_db;
};
