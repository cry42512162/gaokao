#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

/// Simple HTML table parser for extracting structured data from web pages.
/// Used by WebScraper to parse 广东省教育考试院 pages.
class HtmlParser {
public:
    HtmlParser() = default;

    /// Extract all tables from HTML as lists of rows (each row is a list of cell texts)
    QVector<QVector<QStringList>> parseTables(const QString& html);

    /// Extract text content, stripping HTML tags
    static QString stripTags(const QString& html);

    /// Extract text from a specific HTML element by tag and optional class
    static QStringList extractByTag(const QString& html, const QString& tag,
                                     const QString& className = {});

private:
    struct TableData {
        QVector<QStringList> header;
        QVector<QStringList> rows;
    };
};
