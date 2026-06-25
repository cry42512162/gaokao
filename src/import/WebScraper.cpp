#include "import/WebScraper.h"
#include "utils/HtmlParser.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>

// Known URLs for Guangdong education data
static const QString GAOKAO_DATA_URL =
    "https://eea.gd.gov.cn/";

WebScraper::WebScraper(QSqlDatabase& db, QObject* parent)
    : QObject(parent), m_db(db)
{
    m_network = new QNetworkAccessManager(this);
    connect(m_network, &QNetworkAccessManager::finished,
            this, &WebScraper::onReplyFinished);
}

void WebScraper::fetchAdmissionData(int year) {
    QUrl url(GAOKAO_DATA_URL);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      "Mozilla/5.0 (compatible; GaokaoAdvisor/1.0)");

    m_network->get(request);
    // NOTE: Full implementation requires:
    // 1. Navigating to the specific year's admission page
    // 2. Parsing HTML tables
    // 3. Extracting structured data
    // This is a stub that would need customization based on the actual website structure.

    qInfo() << "WebScraper: fetching admission data for year" << year
            << "from" << url.toString();
}

void WebScraper::fetchScoreRankMapping(int year, const QString& subjectGroup) {
    QUrl url(GAOKAO_DATA_URL);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      "Mozilla/5.0 (compatible; GaokaoAdvisor/1.0)");

    m_network->get(request);

    qInfo() << "WebScraper: fetching score-rank mapping for" << year << subjectGroup;
}

void WebScraper::onReplyFinished(QNetworkReply* reply) {
    if (reply->error() != QNetworkReply::NoError) {
        m_lastError = reply->errorString();
        emit scrapingFinished(false, m_lastError);
        reply->deleteLater();
        return;
    }

    QString html = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    // Parse HTML tables using HtmlParser
    HtmlParser parser;
    auto tables = parser.parseTables(html);

    if (tables.isEmpty()) {
        emit scrapingFinished(false, "未找到数据表格");
        return;
    }

    // Process each table...
    // (Full implementation depends on the actual page structure)

    emit scrapingFinished(true, QString("成功获取 %1 个表格").arg(tables.size()));
}
