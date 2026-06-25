#pragma once

#include <QString>
#include <QStringList>
#include <QMetaType>

struct College {
    int id = 0;
    QString name;
    QString code;              // 院校代码
    QString type;              // 综合/理工/师范/医药/农林/语言/政法/体育/艺术/民族
    QString category;          // 本科/专科
    QString location;          // 所在城市
    bool is985 = false;
    bool is211 = false;
    bool isDoubleFirstClass = false;  // 双一流
    QString website;
    QString notes;

    // 用于 QTableView / 筛选
    QString typeLabel() const {
        QStringList tags;
        if (is985) tags << "985";
        if (is211) tags << "211";
        if (isDoubleFirstClass) tags << "双一流";
        return tags.isEmpty() ? type : QString("%1 | %2").arg(type, tags.join("/"));
    }
};

Q_DECLARE_METATYPE(College)
