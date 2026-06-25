#pragma once

#include <QString>
#include <QStringList>
#include <QSqlDatabase>

class ExcelExporter {
public:
    explicit ExcelExporter(QSqlDatabase& db);

    /// Export admission data to a tab-delimited text file (CSV compatible with Excel)
    bool exportAdmissionData(const QString& filePath,
                             const QStringList& collegeNames,
                             int year = -1,
                             const QString& subjectGroup = {});

    /// Export recommendation results
    bool exportRecommendations(const QString& filePath,
                               const QStringList& collegeNames);

    QString lastError() const { return m_lastError; }

private:
    QSqlDatabase& m_db;
    QString m_lastError;
};
