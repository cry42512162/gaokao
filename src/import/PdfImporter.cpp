#include "import/PdfImporter.h"
#include "db/CollegeDao.h"
#include "db/AdmissionDao.h"
#include "db/ScoreRankDao.h"

#include <QFile>
#include <QDir>
#include <QDebug>
#include <QRegularExpression>
#include <QSqlQuery>
#include <QSqlError>
#include <QProcess>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>

PdfImporter::PdfImporter(QSqlDatabase& db) : m_db(db) {}

// ═══════════════════════════════════════════════════════════════
//  Find pdf_extractor.exe near the application
// ═══════════════════════════════════════════════════════════════
static QString findExtractor()
{
    // Look alongside the main executable first
    QString appDir = QCoreApplication::applicationDirPath();
    QString exePath = appDir + "/pdf_extractor.exe";
    if (QFile::exists(exePath))
        return exePath;
    return QString(); // not found
}

// ═══════════════════════════════════════════════════════════════
//  PDF text extraction via pdf_extractor.exe (standalone)
// ═══════════════════════════════════════════════════════════════
QStringList PdfImporter::extractTextLines(const QString& filePath)
{
    QString extractor = findExtractor();
    if (extractor.isEmpty()) {
        m_lastError = "未找到pdf_extractor.exe，请将其放在程序同目录下";
        return {};
    }

    QProcess proc;
    proc.start(extractor, {filePath});
    if (!proc.waitForStarted(10000)) {
        m_lastError = "无法启动pdf_extractor.exe";
        return {};
    }

    if (!proc.waitForFinished(120000)) {
        m_lastError = "PDF文本提取超时（超过120秒）";
        proc.kill();
        return {};
    }

    QString output = QString::fromUtf8(proc.readAllStandardOutput());
    QString errOut = QString::fromUtf8(proc.readAllStandardError());
    if (!errOut.isEmpty())
        qWarning() << "PDF extract stderr:" << errOut;

    // Parse JSON response
    QJsonParseError parseErr;
    QJsonDocument doc = QJsonDocument::fromJson(output.toUtf8(), &parseErr);
    if (parseErr.error != QJsonParseError::NoError) {
        m_lastError = QString("PDF提取输出解析失败: %1\nOutput: %2")
                          .arg(parseErr.errorString(), output.left(500));
        return {};
    }

    QJsonObject root = doc.object();
    if (root.contains("error")) {
        m_lastError = root["error"].toString();
        return {};
    }

    QStringList lines;
    const QJsonArray arr = root["lines"].toArray();
    for (const auto& v : arr)
        lines << v.toString();

    qInfo() << "Extracted" << lines.size() << "lines from" << root["page_count"].toInt() << "pages";
    return lines;
}

// ═══════════════════════════════════════════════════════════════
//  Detect PDF type from first few lines
// ═══════════════════════════════════════════════════════════════
QString PdfImporter::detectPdfType(const QStringList& lines)
{
    for (int i = 0; i < std::min(10, static_cast<int>(lines.size())); ++i) {
        const QString& l = lines[i];
        if (l.contains("投档情况") || l.contains("投档"))
            return "admission";
        if (l.contains("分数段") || l.contains("一分一段") ||
            l.contains("统计表") || l.contains("累计人数"))
            return "score_rank";
    }
    // Heuristic: if lines contain 5-digit college codes → admission
    static QRegularExpression collegeRx(R"(^\d{4,5}$)");
    for (int i = 0; i < std::min(50, static_cast<int>(lines.size())); ++i) {
        if (collegeRx.match(lines[i]).hasMatch() && i + 1 < lines.size() &&
            !lines[i+1].isEmpty() && !lines[i+1][0].isDigit())
            return "admission";
    }
    return "unknown";
}

// ═══════════════════════════════════════════════════════════════
//  Parse admission data (投档情况) — 7-line groups
// ═══════════════════════════════════════════════════════════════
bool PdfImporter::parseAdmissionLines(const QStringList& lines,
                                       int year, const QString& province,
                                       const QString& subjectGroup)
{
    // ── Filter lines: remove headers, footers, empty ──────────────
    QStringList clean;
    static QRegularExpression
        headerRx("(投档情况|院校代码|院校名称|专业组代码|计划数|投档数|投档最低|第\\s*\\d+\\s*页|广东省教育考试院|广东省\\d{4}年)"),
        footerRx("(第\\s*\\d+\\s*页|共\\s*\\d+\\s*页)"),
        numOnlyRx(R"(^\d{4,5}$)");   // college code: 4-5 digits

    for (const auto& line : lines) {
        QString s = line;
        // Remove noise characters that appear in some PDFs
        s.remove(QChar(0x0C)); // form feed
        s = s.trimmed();
        if (s.isEmpty()) continue;
        if (headerRx.match(s).hasMatch()) continue;
        if (footerRx.match(s).hasMatch() && s.length() < 20) continue;
        clean << s;
    }

    if (clean.size() < 7) {
        m_lastError = "PDF文本行数不足，无法解析投档数据";
        return false;
    }

    // ── Find data start ───────────────────────────────────────────
    int startIdx = -1;
    for (int i = 0; i < clean.size(); ++i) {
        if (numOnlyRx.match(clean[i]).hasMatch()) {
            // Verify next line looks like a college name (not a number)
            if (i + 1 < clean.size()) {
                bool isNum;
                clean[i+1].toInt(&isNum);
                if (!isNum) {
                    startIdx = i;
                    break;
                }
            }
        }
    }
    if (startIdx < 0) {
        m_lastError = "未在PDF中找到数据起始位置（院校代码行）";
        return false;
    }

    // ── Parse 7-line groups ───────────────────────────────────────
    //  Pattern: college_code, college_name, group_code, planned, actual, min_score, min_rank
    struct RawRec {
        QString code, name, group;
        int planned = 0, actual = 0, minScore = 0, minRank = 0;
    };
    QVector<RawRec> records;

    for (int i = startIdx; i + 6 < clean.size(); ) {
        QString code = clean[i];
        // Validate: code must be 4-5 digits
        if (!numOnlyRx.match(code).hasMatch()) {
            i++;
            continue;
        }
        // Verify next 6 lines exist
        if (i + 6 >= clean.size()) break;

        QString name = clean[i+1];
        // Skip if name looks like a number (false match)
        bool nameIsNum;
        name.toInt(&nameIsNum);
        if (nameIsNum) { i++; continue; }

        QString group = clean[i+2];
        // group should be 2-3 digits
        bool groupOk;
        group.toInt(&groupOk);
        if (!groupOk || group.length() > 4) { i++; continue; }

        bool ok1, ok2, ok3, ok4;
        int planned  = clean[i+3].toInt(&ok1);
        int actual   = clean[i+4].toInt(&ok2);
        int minScore = clean[i+5].toInt(&ok3);
        int minRank  = clean[i+6].toInt(&ok4);

        if (!ok1 || !ok2 || !ok3 || !ok4) { i++; continue; }
        // Sanity checks
        if (minScore < 100 || minScore > 750) { i++; continue; }
        if (minRank < 1) { i++; continue; }

        records.append({code, name, group, planned, actual, minScore, minRank});
        i += 7;
    }

    if (records.isEmpty()) {
        m_lastError = "未能从PDF中解析出任何投档记录";
        return false;
    }

    qInfo() << "Parsed" << records.size() << "admission records from PDF";

    // ── Pass 1: collect unique colleges ───────────────────────────
    QMap<QString, QPair<QString, QString>> collegeInfo; // code → (name, "")
    for (const auto& r : records) {
        if (!collegeInfo.contains(r.code))
            collegeInfo[r.code] = {r.name, ""};
    }

    // ── Insert colleges ───────────────────────────────────────────
    CollegeDao collegeDao(m_db);
    QMap<QString, int> collegeIds; // code → id
    for (auto it = collegeInfo.begin(); it != collegeInfo.end(); ++it) {
        College c;
        c.name = it.value().first;
        c.code = it.key();
        c.category = "公办"; // default; can be refined later

        auto existing = collegeDao.findByName(c.name);
        if (existing.has_value()) {
            c.id = existing->id;
            if (existing->code.isEmpty() && !c.code.isEmpty()) {
                c.type = existing->type;
                c.category = existing->category;
                c.location = existing->location;
                c.is985 = existing->is985;
                c.is211 = existing->is211;
                c.isDoubleFirstClass = existing->isDoubleFirstClass;
                collegeDao.update(c);
            }
        } else {
            collegeDao.insert(c);
        }
        collegeIds[c.code] = c.id;
    }

    // ── Pass 2: insert admission records ──────────────────────────
    AdmissionDao admissionDao(m_db);

    m_db.transaction();
    QSqlQuery query(m_db);
    // Same column positions as ExcelImporter:
    //   college_id, year, province, batch, subject_group, secondary_subject,
    //   major_group_code, major_name, min_score, min_rank, avg_score, avg_rank,
    //   max_score, enrollment_quota
    // PDF records are at 专业组 level (no major detail) →
    //   use "专业组<code>" as major_name so pivot tables display them
    query.prepare("INSERT OR IGNORE INTO admission_records "
                  "(college_id, year, province, batch, subject_group, secondary_subject, "
                  "major_group_code, major_name, min_score, min_rank, avg_score, avg_rank, "
                  "max_score, enrollment_quota) "
                  "VALUES (?, ?, '广东', '本科批', ?, '', ?, ?, ?, ?, 0, 0, 0, ?)");

    int total = 0;
    for (const auto& r : records) {
        if (!collegeIds.contains(r.code)) continue;
        int cid = collegeIds[r.code];

        // Bind order matches ExcelImporter positions:
        //   1. college_id
        //   2. year
        //   3. subject_group  (首选科目)
        //   4. major_group_code (专业组代码)
        //   5. major_name ← "专业组<code>" so it shows in pivot tables
        //   6. min_score  (投档最低分)
        //   7. min_rank   (投档最低排位)
        //   8. enrollment_quota ← 计划数 (planned)
        query.addBindValue(cid);
        query.addBindValue(year);
        query.addBindValue(subjectGroup);
        query.addBindValue(r.group);
        query.addBindValue(QString("专业组%1").arg(r.group));
        query.addBindValue(r.minScore);
        query.addBindValue(r.minRank);
        query.addBindValue(r.planned);

        if (!query.exec()) {
            qWarning() << "Insert admission failed:" << query.lastError().text();
            m_db.rollback();
            m_lastError = QString("导入失败: %1").arg(query.lastError().text());
            return false;
        }
        total++;
    }
    m_db.commit();

    // ── Generate college-level aggregate records for chart trend ─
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

// ═══════════════════════════════════════════════════════════════
//  Parse score-rank mapping (一分一段表)
// ═══════════════════════════════════════════════════════════════
bool PdfImporter::parseScoreRankLines(const QStringList& lines,
                                       int year, const QString& province,
                                       const QString& subjectGroup)
{
    // ── Filter headers / footers ──────────────────────────────────
    QStringList clean;
    static QRegularExpression
        headerRx("(分数段|一分一段|统计表|文化总分|人数|累计|广东省\\d{4}年|"
                 "第\\s*\\d+\\s*页|广东省教育考试院|^专科$|^附件|含本.*专科.*加分)"),
        numOnlyRx(R"(^\d{2,3}$)");

    for (const auto& line : lines) {
        QString s = line;
        s.remove(QChar(0x0C));
        s = s.trimmed();
        if (s.isEmpty()) continue;
        if (headerRx.match(s).hasMatch()) continue;
        clean << s;
    }

    if (clean.size() < 10) {
        m_lastError = "PDF文本行数不足，无法解析一分一段表";
        return false;
    }

    // ── Parse score-rank data ─────────────────────────────────────
    // The PDF format for each score:
    //   score, ug_count, ug_cumulative, 专科_count, 专科_cumulative
    // All on separate lines.
    //
    // Strategy: scan for score lines (3-digit numbers, possibly with suffix),
    // then read the next 4 numeric lines.

    struct RawSR {
        int score = 0;
        int segCount = 0;
        int cumRank = 0;
    };
    QVector<RawSR> records;

    for (int i = 0; i < clean.size(); ++i) {
        // Try to extract score from line (may have suffix like "（含以上）" or "及以上")
        QString s = clean[i];
        // Remove common suffixes
        static QRegularExpression scoreRx(R"(^(\d{2,3})\s*(?:[（(].*[）)])?\s*$)");
        auto m = scoreRx.match(s);
        if (!m.hasMatch()) continue;

        int score = m.captured(1).toInt();
        if (score < 10 || score > 750) continue;

        // Need at least 4 more numeric lines after this
        if (i + 4 >= clean.size()) break;

        // Read next 4 numeric values
        bool ok[4];
        int vals[4];
        for (int j = 0; j < 4; ++j) {
            vals[j] = clean[i + 1 + j].toInt(&ok[j]);
        }
        if (!ok[0] || !ok[1] || !ok[2] || !ok[3]) continue;

        // vals: [ug_count, ug_cum, 专科_count, 专科_cum]
        // We use the 本科 (undergraduate) cumulative for rank mapping
        int segCount = vals[0];
        int cumRank  = vals[1];

        // Sanity: cumulative should increase as score decreases
        if (cumRank < 1 || segCount < 0) continue;

        records.append({score, segCount, cumRank});
        i += 4; // skip consumed lines
    }

    if (records.isEmpty()) {
        m_lastError = "未能从PDF中解析出任何分数段数据";
        return false;
    }

    // Sort by score descending
    std::sort(records.begin(), records.end(),
              [](const RawSR& a, const RawSR& b) { return a.score > b.score; });

    qInfo() << "Parsed" << records.size() << "score-rank records from PDF";

    // ── Insert into DB ────────────────────────────────────────────
    ScoreRankDao dao(m_db);
    m_db.transaction();

    int count = 0;
    for (const auto& r : records) {
        ScoreRank sr;
        sr.province = province;
        sr.year = year;
        sr.subjectGroup = subjectGroup;
        sr.score = r.score;
        sr.segmentCount = r.segCount;
        sr.cumulativeRank = r.cumRank;
        dao.insert(sr);
        count++;
    }

    m_db.commit();
    qInfo() << "Imported" << count << "score-rank records";
    return count > 10;
}

// ═══════════════════════════════════════════════════════════════
//  Public API
// ═══════════════════════════════════════════════════════════════
bool PdfImporter::importAdmissionData(const QString& filePath,
                                       int year, const QString& province,
                                       const QString& subjectGroup)
{
    QStringList lines = extractTextLines(filePath);
    if (lines.isEmpty())
        return false;

    QString type = detectPdfType(lines);
    if (type == "score_rank") {
        m_lastError = "所选PDF是一分一段表，请选择「一分一段表」导入类型";
        return false;
    }
    if (type == "unknown") {
        qWarning() << "Unknown PDF type, attempting admission parse anyway";
    }

    return parseAdmissionLines(lines, year, province, subjectGroup);
}

bool PdfImporter::importScoreRankMapping(const QString& filePath,
                                          int year, const QString& province,
                                          const QString& subjectGroup)
{
    QStringList lines = extractTextLines(filePath);
    if (lines.isEmpty())
        return false;

    QString type = detectPdfType(lines);
    if (type == "admission") {
        m_lastError = "所选PDF是投档数据，请选择「录取数据」导入类型";
        return false;
    }

    return parseScoreRankLines(lines, year, province, subjectGroup);
}
