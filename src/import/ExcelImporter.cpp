#include "import/ExcelImporter.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "db/ScoreRankDao.h"

#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QRegularExpression>
#include <QSqlQuery>
#include <QSqlError>
#include <algorithm>

ExcelImporter::ExcelImporter(QSqlDatabase& db) : m_db(db) {}

// Split a CSV line respecting quoted fields (Excel format)
static QStringList splitCsvLine(const QString& line, QChar delimiter) {
    QStringList fields;
    QString field;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        QChar c = line[i];
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == delimiter && !inQuotes) {
            fields << field.trimmed();
            field.clear();
        } else {
            field += c;
        }
    }
    fields << field.trimmed();
    return fields;
}

QVector<QStringList> ExcelImporter::parseFile(const QString& filePath) {
    QVector<QStringList> rows;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = QString("无法打开文件: %1").arg(filePath);
        return rows;
    }

    // Read raw bytes
    QByteArray raw = file.readAll();
    file.close();

    // Try UTF-8 first, then UTF-8 with BOM, then GBK
    QString content;
    if (raw.startsWith("\xEF\xBB\xBF")) {
        // UTF-8 BOM
        content = QString::fromUtf8(raw.mid(3));
    } else {
        content = QString::fromUtf8(raw);
        // If UTF-8 decode produced replacement chars, try GBK
        if (content.contains(QChar(0xFFFD))) {
            content = QString::fromLocal8Bit(raw);  // GBK on Chinese Windows
        }
    }

    // Remove BOM
    if (content.startsWith(QChar(0xFEFF)))
        content = content.mid(1);

    // Auto-detect delimiter: count tabs vs commas in first 500 chars
    QString sample = content.left(500);
    int tabCount = sample.count('\t');
    int commaCount = sample.count(',');
    QChar delimiter = (tabCount >= commaCount) ? '\t' : ',';

    // Parse lines: handle quoted fields that may span multiple lines
    QStringList lines;
    QString currentLine;
    bool inQuotes = false;

    for (int i = 0; i < content.size(); ++i) {
        QChar c = content[i];
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if ((c == '\n' || c == '\r') && !inQuotes) {
            if (!currentLine.trimmed().isEmpty())
                lines << currentLine;
            currentLine.clear();
            // Skip \r\n
            if (c == '\r' && i + 1 < content.size() && content[i + 1] == '\n')
                i++;
            continue;
        }
        currentLine += c;
    }
    if (!currentLine.trimmed().isEmpty())
        lines << currentLine;

    if (lines.isEmpty()) {
        m_lastError = "文件为空";
        return rows;
    }

    // Parse each line into fields
    for (const auto& line : lines) {
        if (line.trimmed().startsWith('#'))
            continue;
        rows.append(splitCsvLine(line, delimiter));
    }

    return rows;
}

bool ExcelImporter::detectColumns(const QStringList& headers,
                                   QMap<QString, int>& mapping,
                                   QMap<int, QMap<QString, int>>& yearCols,
                                   QVector<int>& years) {
    // Normalize headers
    QStringList clean;
    for (const auto& h : headers) {
        QString s = h;
        // Remove quotes, newlines, carriage returns
        s.remove('"').remove('\n').remove('\r');
        clean << s.trimmed();
    }

    QSet<int> yearSet;

    // Detect year columns: "24年专业最低录取分排位" etc.
    for (int i = 0; i < clean.size(); ++i) {
        static QRegularExpression yearRx(R"((\d{2,4})年)");
        auto m = yearRx.match(clean[i]);
        if (!m.hasMatch()) continue;

        int y = m.captured(1).toInt();
        if (y < 100) y += 2000;
        if (y < 2000 || y > 2100) continue;

        yearSet.insert(y);
        if (!yearCols.contains(y))
            yearCols[y] = {};

        // Prefer "专业最低" over "专业组最低"
        if (!yearCols[y].contains("min_rank")) {
            if (clean[i].contains("专业最低") ||
                (clean[i].contains("最低") && !clean[i].contains("专业组最低")))
                yearCols[y]["min_rank"] = i;
        }
        if (!yearCols[y].contains("avg_rank")) {
            if (clean[i].contains("平均") && !clean[i].contains("人数"))
                yearCols[y]["avg_rank"] = i;
        }
        if (!yearCols[y].contains("quota")) {
            if (clean[i].contains("录取人数") || clean[i].contains("人数") ||
                clean[i].contains("计划"))
                yearCols[y]["quota"] = i;
        }
    }

    years = QVector<int>(yearSet.begin(), yearSet.end());
    std::sort(years.begin(), years.end());

    // Detect other columns by keyword
    struct { QString key; QStringList keywords; } colDefs[] = {
        {"name",    {"院校名称", "学校名称", "大学名称"}},
        {"code",    {"院校代码", "学校代码", "代码"}},
        {"batch",   {"招生批次", "批次", "录取批次"}},
        {"group_code", {"专业组代码", "专业组"}},
        {"major",   {"专业名称", "专业名", "专业"}},
        {"primary", {"首选科目", "首选", "选考科目", "选科"}},
        {"secondary", {"再选科目", "再选"}},
        {"type",    {"院校类型", "学校类型", "类型"}},
        {"level",   {"院校等级", "学校等级", "等级", "层次"}},
        {"city",    {"所在城市", "城市", "所在地"}},
    };

    for (auto& def : colDefs) {
        for (int i = 0; i < clean.size(); ++i) {
            if (mapping.values().contains(i)) continue; // already mapped
            for (auto& kw : def.keywords) {
                if (clean[i].contains(kw)) {
                    // "专业" should not match "专业组"
                    if (def.key == "major" && clean[i].contains("专业组"))
                        continue;
                    mapping[def.key] = i;
                    break;
                }
            }
            if (mapping.contains(def.key)) break;
        }
    }

    // Ensure required columns
    if (!mapping.contains("name")) {
        m_lastError = "未找到「院校名称」列";
        return false;
    }

    qInfo() << "Detected cols:" << mapping << "years:" << years;
    return true;
}

bool ExcelImporter::parseCollegeInfo(const QString& typeStr, const QString& levelStr,
                                      QString& category, QString& collegeType,
                                      bool& is985, bool& is211, bool& isDouble) {
    if (typeStr.contains("民办")) category = "民办";
    else if (typeStr.contains("独立学院")) category = "独立学院";
    else if (!typeStr.isEmpty()) category = "公办";

    collegeType = typeStr;
    for (const char* p : {"公办 ", "民办 ", "独立学院 "})
        collegeType.replace(p, "");

    is985 = levelStr.contains("985");
    is211 = levelStr.contains("211");
    isDouble = levelStr.contains("双一流");
    return true;
}

bool ExcelImporter::importAdmissionData(const QString& filePath) {
    auto rows = parseFile(filePath);
    if (rows.size() < 2) {
        m_lastError = "文件数据不足";
        return false;
    }

    // Detect columns from header
    QMap<QString, int> col;
    QMap<int, QMap<QString, int>> yearCols;
    QVector<int> years;
    if (!detectColumns(rows[0], col, yearCols, years))
        return false;

    if (years.isEmpty()) {
        m_lastError = "未识别到年份数据列";
        return false;
    }

    int total = 0;

    // Pass 1: collect unique colleges
    QMap<QString, QMap<QString, QString>> collegeInfo; // name -> {code, type, level, city}
    for (int i = 1; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (r.size() <= col["name"]) continue;
        QString name = r[col["name"]].trimmed();
        if (name.isEmpty() || collegeInfo.contains(name)) continue;

        collegeInfo[name]["code"]  = col.contains("code")  ? r.value(col["code"]).trimmed() : "";
        collegeInfo[name]["type"]  = col.contains("type")  ? r.value(col["type"]).trimmed() : "";
        collegeInfo[name]["level"] = col.contains("level") ? r.value(col["level"]).trimmed() : "";
        QString cityRaw = col.contains("city") ? r.value(col["city"]).trimmed() : "";
        QStringList parts = cityRaw.split(' ', Qt::SkipEmptyParts);
        collegeInfo[name]["city"] = parts.isEmpty() ? cityRaw : parts.last();
    }

    // Insert colleges
    CollegeDao collegeDao(m_db);
    QMap<QString, int> collegeIds;
    for (auto it = collegeInfo.begin(); it != collegeInfo.end(); ++it) {
        QString cat, ctype;
        bool is985, is211, isDouble;
        parseCollegeInfo(it.value()["type"], it.value()["level"],
                          cat, ctype, is985, is211, isDouble);

        College c;
        c.name = it.key();
        c.code = it.value()["code"];
        c.type = ctype;
        c.category = cat;
        c.location = it.value()["city"];
        c.is985 = is985;
        c.is211 = is211;
        c.isDoubleFirstClass = isDouble;

        auto existing = collegeDao.findByName(c.name);
        if (existing.has_value()) {
            c.id = existing->id;
            collegeDao.update(c);
        } else {
            collegeDao.insert(c);
        }
        collegeIds[c.name] = c.id;
    }

    // Pass 2: import admission records
    AdmissionDao admissionDao(m_db);
    QSqlQuery clearQ(m_db);
    clearQ.exec("DELETE FROM admission_records WHERE major_name IS NOT NULL AND major_name != ''");

    m_db.transaction();
    QSqlQuery query(m_db);
    query.prepare("INSERT OR IGNORE INTO admission_records "
                  "(college_id, year, province, batch, subject_group, secondary_subject, "
                  "major_group_code, major_name, min_score, min_rank, avg_score, avg_rank, "
                  "max_score, enrollment_quota) "
                  "VALUES (?, ?, '广东', ?, ?, ?, ?, ?, 0, ?, 0, ?, 0, ?)");

    for (int i = 1; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (r.size() <= col["name"]) continue;
        QString name = r[col["name"]].trimmed();
        if (!collegeIds.contains(name)) continue;

        int cid = collegeIds[name];
        QString batch    = col.contains("batch")    ? r.value(col["batch"]).trimmed() : "";
        QString major    = col.contains("major")    ? r.value(col["major"]).trimmed() : "";
        QString group    = col.contains("group_code") ? r.value(col["group_code"]).trimmed() : "";
        QString primary  = col.contains("primary")  ? r.value(col["primary"]).trimmed() : "";
        QString secondary = col.contains("secondary") ? r.value(col["secondary"]).trimmed() : "";

        if (major.isEmpty()) continue;

        for (int year : years) {
            const auto& yc = yearCols[year];
            int minRank = 0, avgRank = 0, quota = 0;
            if (yc.contains("min_rank") && yc["min_rank"] < r.size())
                minRank = r[yc["min_rank"]].trimmed().toInt();
            if (yc.contains("avg_rank") && yc["avg_rank"] < r.size())
                avgRank = r[yc["avg_rank"]].trimmed().toInt();
            if (yc.contains("quota") && yc["quota"] < r.size())
                quota = r[yc["quota"]].trimmed().toInt();

            if (minRank == 0 && avgRank == 0) continue;

            query.addBindValue(cid);
            query.addBindValue(year);
            query.addBindValue(batch);
            query.addBindValue(primary);
            query.addBindValue(secondary);
            query.addBindValue(group);
            query.addBindValue(major);
            query.addBindValue(minRank);
            query.addBindValue(avgRank);
            query.addBindValue(quota);
            if (!query.exec()) {
                qWarning() << "Insert failed:" << query.lastError().text();
                m_db.rollback();
                m_lastError = QString("导入失败: %1").arg(query.lastError().text());
                return false;
            }
            total++;
        }
    }
    m_db.commit();

    // Generate college-level aggregate
    QSqlQuery aggQ(m_db);
    aggQ.exec("DELETE FROM admission_records WHERE major_name = '' OR major_name IS NULL");
    aggQ.exec(R"(
        INSERT INTO admission_records
        (college_id, year, province, batch, subject_group, secondary_subject,
         major_group_code, major_name, min_score, min_rank, avg_score, avg_rank,
         max_score, enrollment_quota)
        SELECT college_id, year, province, batch, subject_group, '', '', '',
            MIN(min_score), MIN(min_rank),
            AVG(avg_score), CAST(AVG(CASE WHEN avg_rank > 0 THEN avg_rank END) AS INTEGER),
            MAX(max_score), SUM(enrollment_quota)
        FROM admission_records
        WHERE major_name IS NOT NULL AND major_name != ''
        GROUP BY college_id, year, province, batch, subject_group
    )");

    qInfo() << "Imported" << total << "admission records," << collegeIds.size() << "colleges";
    return true;
}

bool ExcelImporter::importScoreRankMapping(const QString& filePath,
                                            int year, const QString& province,
                                            const QString& subjectGroup) {
    auto rows = parseFile(filePath);
    if (rows.size() < 2) return false;

    // Detect header: find score/segment/cumulative columns
    QStringList headers;
    for (const auto& h : rows[0]) {
        QString s = h;
        headers << s.replace('\n', "").trimmed();
    }

    int scoreCol = -1, segCol = -1, cumCol = -1;
    for (int i = 0; i < headers.size(); ++i) {
        if (headers[i].contains("分数") || headers[i].contains("成绩")) scoreCol = i;
        if (headers[i].contains("本段") || headers[i].contains("段人数")) segCol = i;
        if (headers[i].contains("累计") || headers[i].contains("累积")) cumCol = i;
    }

    // If no header detected, assume: col0=score, col1=segment, col2=cumulative
    if (scoreCol < 0) scoreCol = 0;
    if (segCol < 0) segCol = 1;
    if (cumCol < 0) cumCol = 2;

    ScoreRankDao dao(m_db);
    m_db.transaction();

    int count = 0;
    for (int i = 1; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (r.size() <= std::max({scoreCol, segCol, cumCol})) continue;

        int score = r[scoreCol].trimmed().toInt();
        if (score < 100 || score > 750) continue;

        int seg = r.value(segCol).trimmed().toInt();
        int cum = r.value(cumCol).trimmed().toInt();

        ScoreRank sr;
        sr.province = province;
        sr.year = year;
        sr.subjectGroup = subjectGroup;
        sr.score = score;
        sr.segmentCount = seg;
        sr.cumulativeRank = cum;
        dao.insert(sr);
        count++;
    }

    m_db.commit();
    qInfo() << "Imported" << count << "score-rank records";
    return count > 10;
}
