"""
一分一段表导入脚本
支持从 PDF (pdftotext) 或文本文件解析。

用法:
  python import_score_rank.py --pdf <文件.pdf> <年份> <选科>
  python import_score_rank.py <文件.txt> <年份> <选科>
  (省份默认: 广东)
"""

import sqlite3, sys, re, subprocess, tempfile
from pathlib import Path

DB_PATH = Path.home() / "AppData" / "Roaming" / "GaokaoAdvisor" / "高考志愿规划师助手" / "gaokao_advisor.db"


def parse_text(text):
    """每行: [分数] [本段] [累计] [本段2] [累计2]; 部分行仅分数"""
    results = []
    for line in text.strip().split('\n'):
        s = line.strip()
        if not s or re.match(r'^\d{1,2}$', s) or s in ('2025','2024','2023','2022','2021'):
            continue
        nums = re.findall(r'\d+', s)
        if not nums:
            continue
        score = int(nums[0])
        if score < 100 or score > 750:
            continue
        seg = int(nums[1]) if len(nums) >= 2 else 0
        cum = int(nums[2]) if len(nums) >= 3 else 0
        results.append((score, seg, cum))
    return results


def pdf_to_text(pdf_path):
    with tempfile.NamedTemporaryFile(suffix='.txt', delete=False) as tmp:
        t = tmp.name
    subprocess.run(['pdftotext', '-layout', str(pdf_path), t], capture_output=True)
    text = Path(t).read_text(encoding='utf-8')
    Path(t).unlink()
    return text


def main():
    if len(sys.argv) < 2:
        print("用法:")
        print("  python import_score_rank.py --pdf <PDF> <年份> <选科>")
        print("  python import_score_rank.py <文本.txt> <年份> <选科>")
        return

    if sys.argv[1] == '--pdf':
        text = pdf_to_text(sys.argv[2])
        year, subject = int(sys.argv[3]), sys.argv[4]
    else:
        text = Path(sys.argv[1]).read_text(encoding='utf-8')
        year, subject = int(sys.argv[2]), sys.argv[3]

    province = '广东'
    results = parse_text(text)

    if len(results) < 50:
        print(f"仅 {len(results)} 条，可能解析失败。前10条:")
        for r in results[:10]:
            print(f"  {r}")
        return

    # 修正: 如果有分数缺失(segment=0)，用前后数据插值
    fixed = []
    prev_cum = None
    for score, seg, cum in results:
        if seg == 0 and cum == 0 and prev_cum is not None:
            # 该分数无人，累计不变
            cum = prev_cum
        fixed.append((score, seg, cum))
        if cum > 0:
            prev_cum = cum

    print(f"解析到 {len(fixed)} 条记录 (年份{year}, {province}, {subject})")
    print(f"  最高: {fixed[0]}, 最低: {fixed[-1]}")

    # 写入数据库
    conn = sqlite3.connect(str(DB_PATH))
    conn.execute("DELETE FROM score_rank_mapping WHERE year=? AND province=? AND subject_group=?",
                 (year, province, subject))
    for score, seg, cum in fixed:
        conn.execute("""
            INSERT OR REPLACE INTO score_rank_mapping (province, year, subject_group, score, segment_count, cumulative_rank)
            VALUES (?, ?, ?, ?, ?, ?)
        """, (province, year, subject, score, seg, cum))
    conn.commit()

    count = conn.execute("SELECT COUNT(*) FROM score_rank_mapping WHERE year=? AND province=?",
                         (year, province)).fetchone()[0]
    conn.close()
    print(f"已导入 {count} 条 → {province} {year}年 {subject}")


if __name__ == "__main__":
    main()
