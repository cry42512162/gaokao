#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QSqlDatabase>
#include <functional>

/// Optional web scraper for 广东省教育考试院 data.
/// Provides methods to fetch latest admission stats and score-rank tables.
class WebScraper : public QObject {
    Q_OBJECT
public:
    explicit WebScraper(QSqlDatabase& db, QObject* parent = nullptr);

    /// Start scraping admission data for a given year
    void fetchAdmissionData(int year);

    /// Start scraping 一分一段表 for a given year and subject
    void fetchScoreRankMapping(int year, const QString& subjectGroup);

    QString lastError() const { return m_lastError; }

signals:
    void scrapingFinished(bool success, const QString& message);
    void progress(int current, int total);

private slots:
    void onReplyFinished(QNetworkReply* reply);

private:
    QNetworkAccessManager* m_network = nullptr;
    QSqlDatabase& m_db;
    QString m_lastError;
};
