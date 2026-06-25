#pragma once

#include <QString>
#include <QMetaType>

/// 一分一段表的一条记录
struct ScoreRank {
    int id = 0;
    QString province;
    int year = 0;
    QString subjectGroup;      // 物理类/历史类
    int score = 0;             // 分数
    int segmentCount = 0;      // 本段人数
    int cumulativeRank = 0;    // 累计位次
};

Q_DECLARE_METATYPE(ScoreRank)
