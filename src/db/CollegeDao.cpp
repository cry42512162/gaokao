#include "db/CollegeDao.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

CollegeDao::CollegeDao(QSqlDatabase& db) : m_db(db) {}

std::optional<College> CollegeDao::findById(int id) {
    QSqlQuery query(m_db);
    query.prepare("SELECT id, name, code, type, category, location, "
                  "is_985, is_211, is_double_first_class, website, notes "
                  "FROM colleges WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next())
        return rowToCollege(query);
    return std::nullopt;
}

std::optional<College> CollegeDao::findByName(const QString& name) {
    QSqlQuery query(m_db);
    query.prepare("SELECT id, name, code, type, category, location, "
                  "is_985, is_211, is_double_first_class, website, notes "
                  "FROM colleges WHERE name = ?");
    query.addBindValue(name);

    if (query.exec() && query.next())
        return rowToCollege(query);
    return std::nullopt;
}

QVector<College> CollegeDao::search(const QString& keyword,
                                     const QString& location,
                                     const QString& type) {
    QVector<College> result;
    QString sql = "SELECT id, name, code, type, category, location, "
                  "is_985, is_211, is_double_first_class, website, notes "
                  "FROM colleges WHERE 1=1";
    QStringList params;

    if (!keyword.isEmpty()) {
        sql += " AND name LIKE ?";
        params << ("%" + keyword + "%");
    }
    if (!location.isEmpty()) {
        sql += " AND location = ?";
        params << location;
    }
    if (!type.isEmpty()) {
        sql += " AND type = ?";
        params << type;
    }
    sql += " ORDER BY is_985 DESC, is_211 DESC, name ASC";

    QSqlQuery query(m_db);
    query.prepare(sql);
    for (const QString& p : params)
        query.addBindValue(p);

    if (query.exec()) {
        while (query.next())
            result.append(rowToCollege(query));
    } else {
        qWarning() << "CollegeDao::search failed:" << query.lastError().text();
    }
    return result;
}

QVector<College> CollegeDao::findAll() {
    return search({}, {}, {});
}

QVector<College> CollegeDao::findByLocation(const QString& location) {
    return search({}, location, {});
}

bool CollegeDao::insert(College& college) {
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO colleges (name, code, type, category, location, "
                  "is_985, is_211, is_double_first_class, website, notes) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(college.name);
    query.addBindValue(college.code);
    query.addBindValue(college.type);
    query.addBindValue(college.category);
    query.addBindValue(college.location);
    query.addBindValue(college.is985 ? 1 : 0);
    query.addBindValue(college.is211 ? 1 : 0);
    query.addBindValue(college.isDoubleFirstClass ? 1 : 0);
    query.addBindValue(college.website);
    query.addBindValue(college.notes);

    if (!query.exec()) {
        qWarning() << "CollegeDao::insert failed:" << query.lastError().text();
        return false;
    }
    college.id = query.lastInsertId().toInt();
    return true;
}

bool CollegeDao::update(const College& college) {
    QSqlQuery query(m_db);
    query.prepare("UPDATE colleges SET name=?, code=?, type=?, category=?, location=?, "
                  "is_985=?, is_211=?, is_double_first_class=?, website=?, notes=? "
                  "WHERE id=?");
    query.addBindValue(college.name);
    query.addBindValue(college.code);
    query.addBindValue(college.type);
    query.addBindValue(college.category);
    query.addBindValue(college.location);
    query.addBindValue(college.is985 ? 1 : 0);
    query.addBindValue(college.is211 ? 1 : 0);
    query.addBindValue(college.isDoubleFirstClass ? 1 : 0);
    query.addBindValue(college.website);
    query.addBindValue(college.notes);
    query.addBindValue(college.id);

    if (!query.exec()) {
        qWarning() << "CollegeDao::update failed:" << query.lastError().text();
        return false;
    }
    return true;
}

bool CollegeDao::remove(int id) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM colleges WHERE id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        qWarning() << "CollegeDao::remove failed:" << query.lastError().text();
        return false;
    }
    return true;
}

int CollegeDao::count() {
    QSqlQuery query(m_db);
    query.exec("SELECT COUNT(*) FROM colleges");
    if (query.next())
        return query.value(0).toInt();
    return 0;
}

College CollegeDao::rowToCollege(const QSqlQuery& query) const {
    College c;
    c.id                  = query.value(0).toInt();
    c.name                = query.value(1).toString();
    c.code                = query.value(2).toString();
    c.type                = query.value(3).toString();
    c.category            = query.value(4).toString();
    c.location            = query.value(5).toString();
    c.is985               = query.value(6).toBool();
    c.is211               = query.value(7).toBool();
    c.isDoubleFirstClass  = query.value(8).toBool();
    c.website             = query.value(9).toString();
    c.notes               = query.value(10).toString();
    return c;
}
