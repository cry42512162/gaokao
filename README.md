# 高考志愿规划师助手

帮助高考志愿规划师高效分析院校录取数据 —— 院校查询、多校对比、位次换算、智能推荐、报告生成。

## 技术栈

- **C++17** + **Qt 6.8** (Widgets / Charts / SQL / Network / PrintSupport)
- **SQLite** 本地数据库
- **CMake 3.20+** 构建系统

## 项目结构

```
├── CMakeLists.txt
├── resources/
│   ├── resources.qrc
│   └── sql/schema.sql          # 数据库建表脚本
└── src/
    ├── main.cpp                 # 入口
    ├── app/Application          # 全局单例，数据库连接
    ├── models/                  # 数据模型 (5个)
    ├── db/                      # 数据访问层 (6个DAO)
    ├── services/                # 业务逻辑层 (5个服务)
    ├── import/                  # 数据导入/导出/爬虫
    ├── ui/                      # 界面层 (8个页面/对话框)
    └── utils/                   # 工具类
```

## 功能模块

| 模块 | 说明 |
|------|------|
| 🔍 院校查询 | 搜索 → 历年录取数据表 + 位次趋势图 |
| 📈 多校对比 | 2-6所院校并排对比 + 折线图 |
| 🔄 位次换算 | 基于一分一段表，跨年份分数/位次转换 |
| 🎯 智能推荐 | 冲/稳/保三档院校匹配 |
| 📥 数据导入 | Excel (.xlsx) 批量导入 |
| 📄 报告生成 | PDF 报告导出 |
| 👤 用户管理 | 多用户独立登录 |

## 构建

### 依赖

```bash
# vcpkg
vcpkg install qt6[core,gui,widgets,sql,charts,network,printsupport]

# 或者官网下载 Qt 6.8+ 安装包
```

### 编译

```bash
cd D:\C++\project1
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.8.0/msvc2022_64"
cmake --build . --config Release
```

### 运行

首次启动会自动创建 SQLite 数据库，默认管理员账户 `admin / admin`。

## Excel 导入格式

### 录取数据
```
院校名称	批次	选科	专业	最低分	最低位次	平均分	平均位次	最高分	招生计划
中山大学	本科批	物理类		650	3500	660	2800	670	200
```

### 一分一段表
```
分数	本段人数	累计人数
750	10	10
749	5	15
...
```

## 开发计划

- [x] Phase 1: 项目骨架、数据库、登录、主界面框架
- [ ] Phase 2: 院校查询、Excel 导入功能完善
- [ ] Phase 3: 多校对比、位次换算、智能推荐
- [ ] Phase 4: 报告生成、网络爬虫、细节打磨

## 数据说明

目前支持 **广东省** 高考录取数据，提供 2021-2024 年历史数据，已有本地数据文件：
- `资料库/` 目录下的 Excel 数据文件
