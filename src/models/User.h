#pragma once

#include <QString>
#include <QDateTime>
#include <QMetaType>

struct User {
    int id = 0;
    QString username;
    QString passwordHash;   // SHA-256 hash
    QString salt;           // random salt
    QString role;           // "admin" | "user"
    QString displayName;
    QString primarySubject;       // 首选科目 (物理/历史)
    QString secondarySubject1;    // 再选科目1 (化学/生物/政治/地理/不限)
    QString secondarySubject2;    // 再选科目2 (化学/生物/政治/地理/不限)
    QDateTime createdAt;

    bool isAdmin() const { return role == "admin"; }
};

Q_DECLARE_METATYPE(User)
