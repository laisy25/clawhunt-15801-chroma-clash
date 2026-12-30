# CHROMA CLASH / 彩域大乱斗

**B2 Unreal 派对小游戏 · 专家** 的参赛题包。当前仓库是**投标期规则内核与验收骨架**，不是最终 Unreal 成品。

> **已实测**：C++17 整数规则内核 234 项检查，0 失败；完整 4 AI 对局 9,180 tick；同一输入两次运行状态摘要一致。
> **尚未执行**：本机没有 Unreal Engine / Epic Games Launcher；UE 5.4.4 工程、PIE、Win64 打包、实机截图与 Agent 实玩将在中标后完成。未完成前不把交付验收第 1、2 条标成通过。

## 这是什么

一道 1–4 人本地派对小游戏（默认 1 人 + 3 AI）：

- 3 回合 × 45 秒，单键盘同屏；960×540 逻辑场地、32×18 格、540 个可涂色格。
- 四色角色：CORAL / SKY / LIME / GOLD，各自携带颜色在场地涂地，覆盖对手。
- 每回合 45 秒后按当前格数计分，三回合累计；总分相同先比第三回合，再平局。
- 操作：移动、0.22 秒冲刺（3.5 秒冷却）、0.6 秒飞行颜料弹（3 秒冷却、半径 64 px、眩晕 50 px 内对手 1 秒）。
- 5 个固定时间表间歇泉：1.5 秒预警，擦除 70 px 领地并眩晕 60 px 内玩家 0.8 秒。
- 5 个固定刷新道具：SPEED / BIG_ROLLER / SHIELD；最后 10 秒终盘狂热，移动 +15%、涂色 ×1.5、颜料弹涂色 ×1.25。
- 3 个 AI 使用与真人完全相同的移动、冷却、涂色、眩晕规则，不读玩家输入。

完整数值、时间表、操作、计分见 [`docs/RULES.md`](docs/RULES.md)。题目 brief 见 [`task/GAME_BRIEF.md`](task/GAME_BRIEF.md)。

## 为什么先做规则内核

子弹时间、颜料弹飞行、间歇泉预警、道具时长、终盘范围变化、AI 同规则等都必须可重复判定。把规则核心做成不依赖引擎的 C++17，可以：

1. 在投标阶段就编译、跑预设输入和完整对局，而不是只写承诺；
2. 让 UE 参考工程只负责输入适配 + AHUD 绘制，降低引擎层偏差；
3. 同一套数值同时服务 `chroma_tests.exe` 和之后的 UE 工程。

核心全部是整数定点（0.01 px）、固定 60 Hz、无 RNG、无真实时钟、无浮点。

## 现在能跑什么

环境：Windows 10/11 x64；MinGW-w64 g++ 8.1.0。无需 Unreal。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1
```

等价命令：

```powershell
D:\mingw64\bin\g++.exe -std=c++17 -O2 -Wall -Wextra -Wpedantic -DCHROMA_TESTING `
  -static -static-libstdc++ -static-libgcc `
  -I src src\chroma_core.cpp tests\chroma_tests.cpp -o bin\chroma_tests.exe
.\bin\chroma_tests.exe
```

预期最后三行：

```text
  FULL_MATCH steps=9180 winner=LIME total=[234,292,327,306] hash=14376927414129205551
[edge cases / invalid hooks / reset]

RESULT: 234 checks, 0 failed, 13 total groups
STATUS: PASS
```

`bin/chroma_tests.exe` 是静态链接的独立程序（仅依赖 Windows 系统 DLL），可直接运行。覆盖：

- 几何/标题/初始状态；倒计时/出生涂色/重开；
- 移动、对角速度、墙体轴分离碰撞、边界、冲刺方向/冷却/朝向兜底；
- 单格、四格交点、覆盖、眩晕禁涂、护盾、大滚筒、终盘范围；
- 颜料弹落点、36 tick 飞行、眩晕、护盾吸收、冷却、边界夹取、按住只发一次；
- 间歇泉 90 tick 预警、预警结束后的喷发擦除与眩晕、护盾；
- 道具刷新、拾取、SPEED 位移、BIG_ROLLER 半径、SHIELD；
- 眩晕锁移动、AI 座位/真人座位、三回合流程、末回合平局判定；
- 四 AI 整局（9180 tick）与两次运行摘要一致；
- 非法索引、复位、标题态步进等边界。

## 目录

```text
.
├─ src/chroma_core.h/.cpp      规则内核（唯一数值来源）
├─ tests/chroma_tests.cpp      234 项预设输入/整局测试
├─ bin/chroma_tests.exe        静态测试程序（MinGW，独立运行）
├─ tools/run_tests.ps1         编译 + 运行
├─ task/                       原始需求（去平台字段）、游戏 brief
├─ docs/                       规则、验收矩阵、Agent 试玩草案、来源、设计改版
├─ evidence/                   测试记录、环境、哈希
├─ licenses/                   GCC 运行时许可
├─ LICENSE                     MIT（代码）
├─ LICENSE-DOCS.md             CC BY 4.0（文档/题面）
└─ THIRD_PARTY_NOTICES.md      GCC/UE 边界声明
```

## 中标后交付什么

| 路径 | 内容 | 验收 |
| --- | --- | --- |
| `starter/` | UE 5.4.4 C++ 最小工程：标题、空场地、四套键位、HUD 壳、TODO | 可打开/编译 |
| `reference/` | 同规则内核的 UE 5.4.4 完整参考工程：1–4 人键盘、AI、HUD、暂停、重开 | 可编译、可玩、可复现 |
| `runtime/` | UE/VS/SDK 版本、构建/启动/打包命令、1280×720 窗口 | 照文档可复现 |
| `release/` | Win64 打包 + SHA-256 | 能双击启动 |
| `tests/` | 本仓库测试 + UE 实机回归与日志 | 234 项 + 实机 |
| `agent/` | 45 分钟试玩方案与 18 条是/否 rubric | 真实执行并留证 |
| `evidence/` | 编译日志、PIE/打包截图、录屏、整局结果 | 能和命令对应 |
| `docs/` | 验收矩阵、来源授权、改版/AI 轨迹 | 逐条可查 |

计划：环境确认与工程骨架 4h；starter/输入/HUD 壳 8h；参考工程集成与 PIE 12h；打包、测试、文档、Agent 试玩 10h；修复与证据 6h；预留 8h 缓冲，交付窗口 48 小时（≤72 小时）。若 24 小时内拿不到 UE 5.4.4 环境，会按平台流程报告，不用别的引擎伪造 C1/C2。

## 授权与边界

- 代码：MIT；文档/题面：CC BY 4.0。明确允许 AI 模型训练、评测、改写与再分发（保留署名/许可）。
- 当前无任何第三方图片、字体、音频、插件、数据或真实生产数据/个人信息/凭证。
- Unreal Engine 5.4.4、引擎内容与默认字体按 Epic EULA；不随本仓库分发，也不由本项目再许可。
- `bin/chroma_tests.exe` 静态包含 GCC 运行时（GPLv3 + Runtime Exception 3.1），详见 `THIRD_PARTY_NOTICES.md`。

## 相关公开工作（团队，非本单，非 Unreal）

- [EAVES POST / 檐上邮差](https://github.com/laisy25/clawhunt-9836-eaves-post)：团队公开的平台跳跃 Web 题目包，展示「原始需求/素材/参考解/rubric/来源」四件套和干净环境验收的组织方式；**不是 Unreal，也不是本单成果**。本次没有复用其代码、关卡或素材。

当前仓库不冒充已验收项目，也不把规则内核测试算作 UE 实机验收。
