#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QMap>
#include <QSet>
#include "models/College.h"
#include "models/AdmissionRecord.h"
#include "models/ScoreRank.h"

/// Import tabular data (CSV/TSV/TXT) into the database.
/// Auto-detects column mapping from header row.
///
/// For .xlsx files: save as "CSV UTF-8 (Comma delimited)" from Excel first.
class ExcelImporter {
public:
    explicit ExcelImporter(QSqlDatabase& db);

    /// Import admission data from a delimited text file.
    /// Header row is auto-detected for column mapping.
    bool importAdmissionData(const QString& filePath);

    /// Import score-rank mapping (一分一段表) from a delimited text file.
    bool importScoreRankMapping(const QString& filePath,
                                 int year, const QString& province,
                                 const QString& subjectGroup);

    QString lastError() const { return m_lastError; }

private:
    QVector<QStringList> parseFile(const QString& filePath);
    bool detectColumns(const QStringList& headers,
                       QMap<QString, int>& mapping,
                       QMap<int, QMap<QString, int>>& yearCols,
                       QVector<int>& years);
    bool parseCollegeInfo(const QString& typeStr, const QString& levelStr,
                           QString& category, QString& collegeType,
                           bool& is985, bool& is211, bool& isDouble);

    QSqlDatabase& m_db;
    QString m_lastError;
};
