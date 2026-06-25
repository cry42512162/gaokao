-- ============================================================
-- 高考志愿规划师助手 — 数据库初始化脚本
-- Target: SQLite 3.x
-- ============================================================

-- 用户表
CREATE TABLE IF NOT EXISTS users (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    username      TEXT UNIQUE NOT NULL,
    password_hash TEXT NOT NULL,
    salt          TEXT NOT NULL,
    role          TEXT NOT NULL DEFAULT 'user',   -- 'admin' | 'user'
    display_name  TEXT,
    created_at    DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- 院校信息表
CREATE TABLE IF NOT EXISTS colleges (
    id                    INTEGER PRIMARY KEY AUTOINCREMENT,
    name                  TEXT NOT NULL,
    code                  TEXT,                    -- 院校代码
    type                  TEXT,                    -- 综合/理工/师范/医药/农林/语言/政法/体育/艺术/民族
    category              TEXT,                    -- 本科/专科
    location              TEXT,                    -- 所在城市
    is_985                INTEGER DEFAULT 0,
    is_211                INTEGER DEFAULT 0,
    is_double_first_class INTEGER DEFAULT 0,      -- 双一流
    website               TEXT,
    notes                 TEXT
);
CREATE INDEX IF NOT EXISTS idx_colleges_name ON colleges(name);
CREATE INDEX IF NOT EXISTS idx_colleges_location ON colleges(location);

-- 录取记录表
CREATE TABLE IF NOT EXISTS admission_records (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,
    college_id       INTEGER REFERENCES colleges(id) ON DELETE CASCADE,
    year             INTEGER NOT NULL,
    province         TEXT NOT NULL DEFAULT '广东',
    batch            TEXT,                         -- 本科批/专科批/提前批
    subject_group    TEXT,                         -- 物理类/历史类/不限
    major_name       TEXT,                         -- 专业名称（NULL=院校整体投档线）
    min_score        REAL,                         -- 最低录取分
    min_rank         INTEGER,                      -- 最低录取位次
    avg_score        REAL,                         -- 平均录取分
    avg_rank         INTEGER,                      -- 平均录取位次
    max_score        REAL,                         -- 最高录取分
    enrollment_quota INTEGER,                      -- 招生计划数
    UNIQUE(college_id, year, province, batch, subject_group, major_name)
);
CREATE INDEX IF NOT EXISTS idx_admission_college ON admission_records(college_id, year);
CREATE INDEX IF NOT EXISTS idx_admission_year_batch ON admission_records(year, province, batch, subject_group);

-- 省份年度统计
CREATE TABLE IF NOT EXISTS province_stats (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,
    province         TEXT NOT NULL,
    year             INTEGER NOT NULL,
    subject_group    TEXT,
    total_examinees  INTEGER,                      -- 当年考生总数
    batch            TEXT,                         -- 批次
    batch_line_score REAL,                         -- 批次线分数
    batch_line_rank  INTEGER,                      -- 批次线对应位次
    UNIQUE(province, year, subject_group, batch)
);

-- 一分一段表
CREATE TABLE IF NOT EXISTS score_rank_mapping (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    province        TEXT NOT NULL,
    year            INTEGER NOT NULL,
    subject_group   TEXT NOT NULL,                 -- 物理类/历史类
    score           INTEGER NOT NULL,              -- 分数
    segment_count   INTEGER NOT NULL,              -- 本段人数
    cumulative_rank INTEGER NOT NULL,              -- 累计位次
    UNIQUE(province, year, subject_group, score)
);
CREATE INDEX IF NOT EXISTS idx_score_rank ON score_rank_mapping(province, year, subject_group, score);

-- 用户收藏
CREATE TABLE IF NOT EXISTS user_favorites (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id    INTEGER REFERENCES users(id) ON DELETE CASCADE,
    college_id INTEGER REFERENCES colleges(id) ON DELETE CASCADE,
    UNIQUE(user_id, college_id)
);

-- 用户笔记
CREATE TABLE IF NOT EXISTS user_notes (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id    INTEGER REFERENCES users(id) ON DELETE CASCADE,
    college_id INTEGER REFERENCES colleges(id) ON DELETE CASCADE,
    note       TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);
