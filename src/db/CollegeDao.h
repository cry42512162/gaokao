#pragma once

#include "models/College.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class CollegeDao {
public:
    explicit CollegeDao(QSqlDatabase& db);

    std::optional<College> findById(int id);
    std::optional<College> findByName(const QString& name);
    QVector<College> search(const QString& keyword,
                            const QString& location = {},
                            const QString& type = {});
    QVector<College> findAll();
    QVector<College> findByLocation(const QString& location);

    bool insert(College& college);     // sets college.id
    bool update(const College& college);
    bool remove(int id);

    int count();

private:
    College rowToCollege(const class QSqlQuery& query) const;
    QSqlDatabase& m_db;
};
