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

/// Import tabular data from official Guangdong Education PDFs.
///
/// Supports two PDF types:
///   1. 投档情况 (admission data) — college code, name, major group,
///      planned/actual enrollment, min score, min rank
///   2. 一分一段表 (score-rank mapping) — score, segment count, cumulative rank
///
/// Text extraction uses a bundled Python helper with PyMuPDF (fitz).
class PdfImporter {
public:
    explicit PdfImporter(QSqlDatabase& db);

    /// Import admission data from a 投档情况 PDF.
    bool importAdmissionData(const QString& filePath, int year,
                             const QString& province, const QString& subjectGroup);

    /// Import score-rank mapping from a 一分一段表 PDF.
    bool importScoreRankMapping(const QString& filePath, int year,
                                 const QString& province, const QString& subjectGroup);

    QString lastError() const { return m_lastError; }

private:
    /// Run the Python PDF extractor and return a list of text lines.
    QStringList extractTextLines(const QString& filePath);

    /// Determine PDF type from content: "admission" or "score_rank"
    QString detectPdfType(const QStringList& lines);

    // ─── Admission (投档) parsers ───────────────────────────────
    bool parseAdmissionLines(const QStringList& lines, int year,
                             const QString& province, const QString& subjectGroup);

    // ─── Score-rank (一分一段表) parsers ─────────────────────────
    bool parseScoreRankLines(const QStringList& lines, int year,
                             const QString& province, const QString& subjectGroup);

    QSqlDatabase& m_db;
    QString m_lastError;
};
