#pragma once

#include <QString>
#include <QMetaType>

struct AdmissionRecord {
    int id = 0;
    int collegeId = 0;
    int year = 0;
    QString province = "广东";
    QString batch;             // 本科批/专科批/提前批
    QString subjectGroup;        // 首选科目 (物理/历史)
    QString secondarySubject;    // 再选科目 (化学/生物/政治/地理/不限)
    QString majorGroupCode;      // 专业组代码（如 201, 202）
    QString majorName;         // 专业名称，NULL等价于院校整体投档线
    double minScore = 0.0;
    int minRank = 0;
    double avgScore = 0.0;
    int avgRank = 0;
    double maxScore = 0.0;
    int enrollmentQuota = 0;   // 招生计划数

    bool isOverall() const { return majorName.isEmpty(); }
};

Q_DECLARE_METATYPE(AdmissionRecord)
