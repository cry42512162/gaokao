#pragma once

#include <QString>
#include <QMetaType>

struct ProvinceStats {
    int id = 0;
    QString province;
    int year = 0;
    QString subjectGroup;
    int totalExaminees = 0;      // 当年考生总数
    QString batch;               // 批次
    double batchLineScore = 0.0; // 批次线分数
    int batchLineRank = 0;       // 批次线对应位次
};

Q_DECLARE_METATYPE(ProvinceStats)
