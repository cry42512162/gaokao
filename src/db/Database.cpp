#include "db/Database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QTextStream>
#include <QDebug>
#include <QCoreApplication>
#include <QDir>

Database& Database::instance() {
    static Database inst;
    return inst;
}

Database::~Database() {
    close();
}

bool Database::initialize(const QString& dbPath) {
    m_dbPath = dbPath;

    // Ensure parent directory exists
    QDir().mkpath(QFileInfo(dbPath).absolutePath());

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qCritical() << "Failed to open database:" << m_db.lastError().text();
        return false;
    }

    // Enable WAL mode for better concurrent performance
    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA journal_mode=WAL");
    pragma.exec("PRAGMA foreign_keys=ON");

    if (!createTables()) {
        qCritical() << "Failed to create tables";
        return false;
    }

    qInfo() << "Database initialized at" << dbPath;
    return true;
}

QSqlDatabase& Database::connection() {
    return m_db;
}

void Database::close() {
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool Database::beginTransaction() {
    return m_db.transaction();
}

bool Database::commit() {
    return m_db.commit();
}

bool Database::rollback() {
    return m_db.rollback();
}

bool Database::createTables() {
    // Embedded SQL schema — no external file dependency
    static const QString schema = QStringLiteral(R"SQL(
        CREATE TABLE IF NOT EXISTS users (
            id            INTEGER PRIMARY KEY AUTOINCREMENT,
            username      TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL,
            salt          TEXT NOT NULL,
            role          TEXT NOT NULL DEFAULT 'user',
            display_name  TEXT,
            primary_subject TEXT DEFAULT '',
            secondary_subject1 TEXT DEFAULT '',
            secondary_subject2 TEXT DEFAULT '',
            created_at    DATETIME DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS colleges (
            id                    INTEGER PRIMARY KEY AUTOINCREMENT,
            name                  TEXT NOT NULL,
            code                  TEXT,
            type                  TEXT,
            category              TEXT,
            location              TEXT,
            is_985                INTEGER DEFAULT 0,
            is_211                INTEGER DEFAULT 0,
            is_double_first_class INTEGER DEFAULT 0,
            website               TEXT,
            notes                 TEXT
        );
        CREATE INDEX IF NOT EXISTS idx_colleges_name ON colleges(name);
        CREATE INDEX IF NOT EXISTS idx_colleges_location ON colleges(location);

        CREATE TABLE IF NOT EXISTS admission_records (
            id               INTEGER PRIMARY KEY AUTOINCREMENT,
            college_id       INTEGER REFERENCES colleges(id) ON DELETE CASCADE,
            year             INTEGER NOT NULL,
            province         TEXT NOT NULL DEFAULT '广东',
            batch            TEXT,
            subject_group    TEXT,
            secondary_subject TEXT,
            major_group_code TEXT,
            major_name       TEXT,
            min_score        REAL,
            min_rank         INTEGER,
            avg_score        REAL,
            avg_rank         INTEGER,
            max_score        REAL,
            enrollment_quota INTEGER,
            UNIQUE(college_id, year, province, batch, subject_group, secondary_subject, major_group_code, major_name)
        );
        CREATE INDEX IF NOT EXISTS idx_admission_college ON admission_records(college_id, year);
        CREATE INDEX IF NOT EXISTS idx_admission_year_batch ON admission_records(year, province, batch, subject_group);

        CREATE TABLE IF NOT EXISTS province_stats (
            id               INTEGER PRIMARY KEY AUTOINCREMENT,
            province         TEXT NOT NULL,
            year             INTEGER NOT NULL,
            subject_group    TEXT,
            total_examinees  INTEGER,
            batch            TEXT,
            batch_line_score REAL,
            batch_line_rank  INTEGER,
            UNIQUE(province, year, subject_group, batch)
        );

        CREATE TABLE IF NOT EXISTS score_rank_mapping (
            id              INTEGER PRIMARY KEY AUTOINCREMENT,
            province        TEXT NOT NULL,
            year            INTEGER NOT NULL,
            subject_group   TEXT NOT NULL,
            score           INTEGER NOT NULL,
            segment_count   INTEGER NOT NULL,
            cumulative_rank INTEGER NOT NULL,
            UNIQUE(province, year, subject_group, score)
        );
        CREATE INDEX IF NOT EXISTS idx_score_rank ON score_rank_mapping(province, year, subject_group, score);

        CREATE TABLE IF NOT EXISTS user_favorites (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id    INTEGER REFERENCES users(id) ON DELETE CASCADE,
            college_id INTEGER REFERENCES colleges(id) ON DELETE CASCADE,
            UNIQUE(user_id, college_id)
        );

        CREATE TABLE IF NOT EXISTS user_notes (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id    INTEGER REFERENCES users(id) ON DELETE CASCADE,
            college_id INTEGER REFERENCES colleges(id) ON DELETE CASCADE,
            note       TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );
    )SQL");

    QStringList statements = schema.split(';', Qt::SkipEmptyParts);

    QSqlQuery query(m_db);
    for (const QString& stmt : statements) {
        QString trimmed = stmt.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith("--"))
            continue;

        if (!query.exec(trimmed)) {
            qCritical() << "SQL Error:" << query.lastError().text()
                        << "\nStatement:" << trimmed.left(120);
            return false;
        }
    }

    qInfo() << "Database tables created successfully";
    return true;
}
