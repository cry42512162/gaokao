#include "utils/HtmlParser.h"

#include <QRegularExpression>

QVector<QVector<QStringList>> HtmlParser::parseTables(const QString& html) {
    QVector<QVector<QStringList>> result;

    // Simple regex-based table extraction
    QRegularExpression tableRx("<table[^>]*>(.*?)</table>",
                                QRegularExpression::CaseInsensitiveOption |
                                QRegularExpression::DotMatchesEverythingOption);

    auto it = tableRx.globalMatch(html);
    while (it.hasNext()) {
        auto match = it.next();
        QString tableContent = match.captured(1);
        QVector<QStringList> tableData;

        // Extract rows
        QRegularExpression rowRx("<tr[^>]*>(.*?)</tr>",
                                  QRegularExpression::CaseInsensitiveOption |
                                  QRegularExpression::DotMatchesEverythingOption);
        auto rowIt = rowRx.globalMatch(tableContent);
        while (rowIt.hasNext()) {
            auto rowMatch = rowIt.next();
            QString rowContent = rowMatch.captured(1);

            // Extract cells (th or td)
            QRegularExpression cellRx("<t[hd][^>]*>(.*?)</t[hd]>",
                                       QRegularExpression::CaseInsensitiveOption |
                                       QRegularExpression::DotMatchesEverythingOption);
            QStringList cells;
            auto cellIt = cellRx.globalMatch(rowContent);
            while (cellIt.hasNext()) {
                auto cellMatch = cellIt.next();
                cells << stripTags(cellMatch.captured(1)).trimmed();
            }
            if (!cells.isEmpty())
                tableData.append(cells);
        }

        if (!tableData.isEmpty())
            result.append(tableData);
    }

    return result;
}

QString HtmlParser::stripTags(const QString& html) {
    return QString(html).remove(QRegularExpression("<[^>]*>"))
                        .replace("&nbsp;", " ")
                        .replace("&lt;", "<")
                        .replace("&gt;", ">")
                        .replace("&amp;", "&")
                        .replace("&quot;", "\"");
}

QStringList HtmlParser::extractByTag(const QString& html, const QString& tag,
                                      const QString& className) {
    QStringList result;
    QString pattern;

    if (className.isEmpty()) {
        pattern = QString("<%1[^>]*>(.*?)</%1>").arg(tag);
    } else {
        pattern = QString("<%1[^>]*class=\"[^\"]*%2[^\"]*\"[^>]*>(.*?)</%1>")
                      .arg(tag, className);
    }

    QRegularExpression rx(pattern,
                           QRegularExpression::CaseInsensitiveOption |
                           QRegularExpression::DotMatchesEverythingOption);

    auto it = rx.globalMatch(html);
    while (it.hasNext()) {
        auto match = it.next();
        result << stripTags(match.captured(1)).trimmed();
    }

    return result;
}
