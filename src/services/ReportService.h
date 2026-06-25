#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

class ReportService {
public:
    explicit ReportService(QSqlDatabase& db);

    /// Generate a PDF report
    bool generatePdfReport(const QString& outputPath,
                           const QStringList& collegeNames,
                           const QString& reportType,
                           int year = -1);  // -1 = all years

    QString lastError() const { return m_lastError; }

private:
    QString buildHtmlReport(const QStringList& collegeNames,
                            const QString& reportType,
                            int year);

    QSqlDatabase& m_db;
    QString m_lastError;
};
