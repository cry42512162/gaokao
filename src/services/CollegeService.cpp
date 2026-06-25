#include "services/CollegeService.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"

#include <QSqlQuery>

CollegeService::CollegeService(QSqlDatabase& db) : m_db(db) {}

QVector<College> CollegeService::search(const QString& keyword,
                                         const QString& location,
                                         const QString& type) {
    CollegeDao dao(m_db);
    return dao.search(keyword, location, type);
}

std::optional<CollegeDetail> CollegeService::getDetail(int collegeId) {
    CollegeDao collegeDao(m_db);
    AdmissionDao admissionDao(m_db);

    auto college = collegeDao.findById(collegeId);
    if (!college.has_value())
        return std::nullopt;

    CollegeDetail detail;
    detail.college = college.value();
    detail.records = admissionDao.findByCollege(collegeId);
    detail.overallRecords = admissionDao.findOverallByCollege(collegeId);

    return detail;
}

QVector<AdmissionRecord> CollegeService::getOverallRecords(int collegeId) {
    AdmissionDao dao(m_db);
    return dao.findOverallByCollege(collegeId);
}

QVector<College> CollegeService::getByIds(const QVector<int>& ids) {
    QVector<College> result;
    CollegeDao dao(m_db);
    for (int id : ids) {
        auto c = dao.findById(id);
        if (c.has_value())
            result.append(c.value());
    }
    return result;
}

QStringList CollegeService::allLocations() {
    QStringList locations;
    QSqlQuery query(m_db);
    query.exec("SELECT DISTINCT location FROM colleges ORDER BY location");
    while (query.next()) {
        QString loc = query.value(0).toString();
        if (!loc.isEmpty())
            locations << loc;
    }
    return locations;
}
