"""
高考志愿规划师助手 — Excel 数据导入脚本 (v2 自动识别列)
自动识别表头，提取院校信息和历年录取数据。

用法: python import_data.py [excel文件路径]
"""

import sqlite3
import openpyxl
import re
import sys
from pathlib import Path

# ─── 配置 ───────────────────────────────────────────────────
DB_PATH = Path.home() / "AppData/Roaming/GaokaoAdvisor/高考志愿规划师助手/gaokao_advisor.db"
DEFAULT_XLSX = Path(r"D:\C++\project1\资料库\物化生_0612_广东省2021~2024年高考录取数据.xlsx")

def log(msg):
    print(f"  {msg}")

# ─── 数据库连接 ─────────────────────────────────────────────
def get_db():
    conn = sqlite3.connect(str(DB_PATH))
    conn.execute("PRAGMA foreign_keys = ON")
    conn.execute("PRAGMA journal_mode = WAL")
    return conn

# ─── 表头识别 ───────────────────────────────────────────────
def detect_columns(headers):
    """
    自动识别表头，返回列索引映射 (0-based)。
    支持中文/带换行/年份前缀等各种格式。
    """
    mapping = {}
    # 规范化表头：去换行、去多余空格
    clean = [h.replace('\n', '').replace('\r', '').strip() if h else '' for h in headers]

    # 先找出所有年份列 (格式: "XX年...最低录取分排位" 等)
    year_rank_cols = {}   # year -> {'min_rank': col, 'avg_rank': col, 'quota': col}
    year_seen = set()

    for i, h in enumerate(clean):
        y = None
        # Extract year from header (2-digit or 4-digit)
        ym = re.match(r'(\d{2,4})年', h)
        if ym:
            y = int(ym.group(1))
            if y < 100:
                y += 2000

        if y is None:
            continue

        year_seen.add(y)
        if y not in year_rank_cols:
            year_rank_cols[y] = {}

        # Prefer "专业最低" over "专业组最低" (don't overwrite existing)
        if 'min_rank' not in year_rank_cols[y]:
            if '专业最低' in h or ('最低' in h and '专业组最低' not in h):
                year_rank_cols[y]['min_rank'] = i
                continue

        if 'avg_rank' not in year_rank_cols[y]:
            if '平均' in h and '人数' not in h:
                year_rank_cols[y]['avg_rank'] = i
                continue

        if 'quota' not in year_rank_cols[y]:
            if re.search(r'(录取人数|人数|计划)', h):
                year_rank_cols[y]['quota'] = i
                continue

    mapping['years'] = sorted(year_seen)
    mapping['year_cols'] = year_rank_cols

    # 识别其他关键列
    name_keywords = {'院校名称', '学校名称', '大学名称', '高校名称'}
    code_keywords = {'院校代码', '学校代码', '院校\n代码', '代码'}
    batch_keywords = {'招生批次', '批次', '录取批次'}
    major_keywords = {'专业名称', '专业名', '专业'}
    group_code_keywords = {'专业组代码', '专业组', '24年专业组代码', '专业组\n代码'}
    primary_keywords = {'首选科目', '首选', '选考科目', '选科'}
    secondary_keywords = {'再选科目', '再选'}
    type_keywords = {'院校类型', '学校类型', '类型'}
    level_keywords = {'院校等级', '学校等级', '等级', '层次'}
    city_keywords = {'所在城市', '城市', '所在地', '所在省市'}

    keyword_map = {
        'name': name_keywords,
        'code': code_keywords,
        'batch': batch_keywords,
        'group_code': group_code_keywords,  # before major!
        'major': major_keywords,
        'primary': primary_keywords,
        'secondary': secondary_keywords,
        'type': type_keywords,
        'level': level_keywords,
        'city': city_keywords,
    }

    for key, keywords in keyword_map.items():
        for i, h in enumerate(clean):
            if key in mapping:
                break
            # Skip already-mapped columns for conflicting keywords
            if i in mapping.values():
                continue
            for kw in keywords:
                if kw in h:
                    # Special: '专业' should not match '专业组'
                    if key == 'major' and '专业组' in h:
                        continue
                    mapping[key] = i
                    break

    # 打印识别结果
    print("  识别到的列映射:")
    for key, col in sorted(mapping.items(), key=lambda x: str(x[1])):
        if key == 'year_cols':
            for y, cols in sorted(col.items()):
                print(f"    {y}年: min_rank=col{cols.get('min_rank','?')}, "
                      f"avg_rank=col{cols.get('avg_rank','?')}, quota=col{cols.get('quota','?')}")
        elif key != 'years':
            print(f"    {key}: col{col} ({clean[col]})")

    return mapping


def parse_college_info(type_str, level_str):
    """从「公办 综合类」「211 985 双一流+」中提取字段"""
    category = ""
    if "民办" in type_str: category = "民办"
    elif "独立学院" in type_str: category = "独立学院"
    elif "公办" in type_str: category = "公办"

    type_only = type_str
    for p in ["公办 ", "民办 ", "独立学院 "]:
        type_only = type_only.replace(p, "")

    return {
        'type': type_only,
        'category': category,
        'is_985': "985" in level_str,
        'is_211': "211" in level_str,
        'is_double': "双一流" in level_str,
    }


def main(xlsx_path=None):
    if xlsx_path is None:
        xlsx_path = DEFAULT_XLSX
    xlsx_path = Path(xlsx_path)

    print("=" * 60)
    print("高考志愿规划师助手 — 数据导入工具 v2")
    print(f"数据库: {DB_PATH}")
    print(f"Excel:  {xlsx_path}")
    print("=" * 60)

    if not xlsx_path.exists():
        print(f"❌ 找不到文件: {xlsx_path}")
        return

    # ─── 读取 Excel ─────────────────────────────────────────
    print("\n📖 读取 Excel 文件...")
    wb = openpyxl.load_workbook(str(xlsx_path), data_only=True)
    ws = wb[wb.sheetnames[0]]
    log(f"Sheet: {ws.title}  |  行数: {ws.max_row}  |  列数: {ws.max_column}")

    # ─── 读取表头并识别 ─────────────────────────────────────
    headers = [str(ws.cell(1, c).value or '') for c in range(1, ws.max_column + 1)]
    print("\n🔍 自动识别表头...")
    col = detect_columns(headers)

    required = ['name', 'major']
    missing = [r for r in required if r not in col]
    if missing:
        print(f"❌ 无法识别的必要列: {missing}")
        print("   请确保表头包含「院校名称」和「专业」")
        return

    if not col.get('years'):
        print("❌ 未识别到任何年份列")
        return

    # ─── 连接数据库并清空 ───────────────────────────────────
    conn = get_db()
    conn.execute("DELETE FROM admission_records")
    conn.execute("DELETE FROM colleges")
    conn.execute("DELETE FROM sqlite_sequence WHERE name IN ('colleges','admission_records')")
    conn.commit()
    log("已清空旧数据")

    # ─── 第一遍：收集院校 ───────────────────────────────────
    print("\n🏫 收集院校信息...")
    colleges = {}

    for row_idx in range(2, ws.max_row + 1):
        name = str(ws.cell(row_idx, col['name'] + 1).value or "").strip()
        if not name or len(name) < 2:
            continue
        if name in colleges:
            continue

        code_val = str(ws.cell(row_idx, col.get('code', -1) + 1).value or "").strip() if 'code' in col else ""
        raw_type = str(ws.cell(row_idx, col.get('type', -1) + 1).value or "").strip() if 'type' in col else ""
        raw_level = str(ws.cell(row_idx, col.get('level', -1) + 1).value or "").strip() if 'level' in col else ""
        city_raw = str(ws.cell(row_idx, col.get('city', -1) + 1).value or "").strip() if 'city' in col else ""

        info = parse_college_info(raw_type, raw_level)
        parts = city_raw.split()
        info['code'] = code_val
        info['location'] = parts[-1] if parts else city_raw
        colleges[name] = info

    log(f"共 {len(colleges)} 所唯一院校")

    # ─── 写入院校 ──────────────────────────────────────────
    print("\n💾 写入院校数据...")
    college_ids = {}
    cursor = conn.cursor()
    for name, info in colleges.items():
        cursor.execute("""
            INSERT INTO colleges (name, code, type, category, location,
                is_985, is_211, is_double_first_class)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?)
        """, (name, info['code'], info['type'], info['category'],
              info['location'],
              1 if info['is_985'] else 0,
              1 if info['is_211'] else 0,
              1 if info['is_double'] else 0))
        college_ids[name] = cursor.lastrowid
    conn.commit()
    log(f"已写入 {len(college_ids)} 所院校")

    # ─── 第二遍：录取数据 ──────────────────────────────────
    print(f"\n📊 读取录取数据 (年份: {col['years']})...")

    total = 0
    batch_size = 2000
    insert_buffer = []

    for row_idx in range(2, ws.max_row + 1):
        name = str(ws.cell(row_idx, col['name'] + 1).value or "").strip()
        if name not in college_ids:
            continue

        cid = college_ids[name]
        batch_val = str(ws.cell(row_idx, col.get('batch', -1) + 1).value or "").strip() if 'batch' in col else ""
        major_val = str(ws.cell(row_idx, col['major'] + 1).value or "").strip()
        group_val = str(ws.cell(row_idx, col.get('group_code', -1) + 1).value or "").strip() if 'group_code' in col else ""
        subject_val = str(ws.cell(row_idx, col.get('primary', -1) + 1).value or "").strip() if 'primary' in col else ""
        sec_subject_val = str(ws.cell(row_idx, col.get('secondary', -1) + 1).value or "").strip() if 'secondary' in col else ""

        for year, ycols in col['year_cols'].items():
            min_rank = 0
            avg_rank = 0
            quota = 0

            if 'min_rank' in ycols:
                v = ws.cell(row_idx, ycols['min_rank'] + 1).value
                try: min_rank = int(v) if v else 0
                except: pass
            if 'avg_rank' in ycols:
                v = ws.cell(row_idx, ycols['avg_rank'] + 1).value
                try: avg_rank = int(v) if v else 0
                except: pass
            if 'quota' in ycols:
                v = ws.cell(row_idx, ycols['quota'] + 1).value
                try: quota = int(v) if v else 0
                except: pass

            if min_rank == 0 and avg_rank == 0:
                continue

            insert_buffer.append((
                cid, year, '广东', batch_val, subject_val, sec_subject_val,
                group_val, major_val,
                0.0, min_rank, 0.0, avg_rank, 0.0, quota
            ))

            if len(insert_buffer) >= batch_size:
                cursor.executemany("""
                    INSERT OR IGNORE INTO admission_records
                    (college_id, year, province, batch, subject_group, secondary_subject,
                     major_group_code, major_name,
                     min_score, min_rank, avg_score, avg_rank, max_score, enrollment_quota)
                    VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                """, insert_buffer)
                conn.commit()
                total += len(insert_buffer)
                insert_buffer.clear()
                log(f"  已处理 {total} 条记录...")

    # 写入剩余
    if insert_buffer:
        cursor.executemany("""
            INSERT OR IGNORE INTO admission_records
            (college_id, year, province, batch, subject_group, secondary_subject,
             major_group_code, major_name,
             min_score, min_rank, avg_score, avg_rank, max_score, enrollment_quota)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        """, insert_buffer)
        conn.commit()
        total += len(insert_buffer)
    wb.close()
    log(f"共写入 {total} 条录取记录")

    # ─── 生成院校级总投档线 ────────────────────────────────
    print("\n📊 生成院校级整体投档线...")
    conn.execute("DELETE FROM admission_records WHERE major_name = '' OR major_name IS NULL")
    conn.execute("""
        INSERT INTO admission_records
        (college_id, year, province, batch, subject_group, secondary_subject,
         major_group_code, major_name,
         min_score, min_rank, avg_score, avg_rank, max_score, enrollment_quota)
        SELECT college_id, year, province, batch, subject_group, '', '', '',
            MIN(min_score), MIN(min_rank),
            AVG(avg_score), CAST(AVG(CASE WHEN avg_rank > 0 THEN avg_rank END) AS INTEGER),
            MAX(max_score), SUM(enrollment_quota)
        FROM admission_records
        WHERE major_name IS NOT NULL AND major_name != ''
        GROUP BY college_id, year, province, batch, subject_group
    """)
    conn.commit()

    overall = conn.execute("""
        SELECT COUNT(*) FROM admission_records WHERE major_name = '' OR major_name IS NULL
    """).fetchone()[0]
    log(f"已生成 {overall} 条院校整体投档线")

    # ─── 统计 ──────────────────────────────────────────────
    print("\n" + "=" * 60)
    print("📋 导入完成！")
    print("-" * 60)
    stats = conn.execute("""
        SELECT year, COUNT(*), COUNT(DISTINCT college_id),
               MIN(min_rank), MAX(min_rank)
        FROM admission_records WHERE min_rank > 0
        GROUP BY year ORDER BY year
    """).fetchall()
    for s in stats:
        print(f"  {s[0]}年: {s[1]}条 | {s[2]}所院校 | 排位 {s[3]}~{s[4]}")
    print(f"\n  院校总数: {conn.execute('SELECT COUNT(*) FROM colleges').fetchone()[0]}")
    print(f"  记录总数: {total}")
    conn.close()
    print("\n✅ 全部完成！")


if __name__ == "__main__":
    xlsx = sys.argv[1] if len(sys.argv) > 1 else None
    main(xlsx)
