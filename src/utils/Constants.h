#pragma once

#include <QString>

namespace Constants {

// ─── Application ────────────────────────────────────────────
constexpr const char* APP_NAME        = "高考志愿规划师助手";
constexpr const char* APP_VERSION     = "1.0.0";
constexpr const char* ORG_NAME        = "GaokaoAdvisor";
constexpr const char* DB_FILENAME     = "gaokao_advisor.db";

// ─── Data ───────────────────────────────────────────────────
constexpr const char* DEFAULT_PROVINCE = "广东";
constexpr int MIN_YEAR                = 2020;
constexpr int MAX_YEAR                = 2026;

// ─── Subject groups ─────────────────────────────────────────
inline const QStringList subjectGroups() {
    return {"物理类", "历史类", "不限"};
}

// ─── Batches ────────────────────────────────────────────────
inline const QStringList batches() {
    return {"本科批", "专科批", "提前批"};
}

// ─── College types ──────────────────────────────────────────
inline const QStringList collegeTypes() {
    return {"综合", "理工", "师范", "医药", "农林", "语言", "政法", "体育", "艺术", "民族", "军事"};
}

// ─── Recommendation ────────────────────────────────────────
constexpr double REACH_THRESHOLD   = 0.90;  // 冲刺: avg_rank <= 考生位次 * 0.9
constexpr double STABLE_LOW        = 0.90;  // 稳妥下界
constexpr double STABLE_HIGH       = 1.10;  // 稳妥上界
constexpr double SAFETY_THRESHOLD  = 1.10;  // 保底: avg_rank >= 考生位次 * 1.1

// ─── UI ─────────────────────────────────────────────────────
constexpr int WINDOW_WIDTH  = 1280;
constexpr int WINDOW_HEIGHT = 800;
constexpr int SIDEBAR_WIDTH = 200;
constexpr int NAV_ICON_SIZE = 24;

} // namespace Constants
