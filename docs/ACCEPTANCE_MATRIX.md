# 验收矩阵

客户原文的五条验收标准逐条对应。**当前阶段只完成投标期规则内核与来源/测试骨架；Unreal 交付项中标后补齐。**

| # | 客户验收标准 | 交付物 | 检查方法 | 达标条件 | 当前状态 |
| --- | --- | --- | --- | --- | --- |
| 1 | 一道完整的「派对小游戏·Unreal」题：原始需求、起始工程/素材、运行环境、参考成品齐全 | `task/ORIGINAL_REQUIREMENT.md`、`task/GAME_BRIEF.md`、`docs/RULES.md`；中标后补 `starter/`、`reference/`、`runtime/`、`release/` | 清单逐项存在性检查；`starter` 与 `reference` 在 UE 5.4.4 打开；打包目录生成；`docs/ACCEPTANCE_MATRIX.md` 审核 | 五个部分在同一仓库/发布页可定位；UE 工程能打开、能编译；Win64 包可启动 | 原始需求、brief、规则、来源和规则测试已在位；**UE 工程/打包未完成，C1 当前不记通过** |
| 2 | 参考工程能在所述环境运行，游戏可玩、任务可验收 | UE 5.4.4 C++ `reference/`；Win64 打包；环境文档与截图/日志 | 在中标后环境执行：`Build.bat ChromaClashEditor Win64 Development`；`UnrealEditor.exe ... -game -windowed -resx=1280 -resy=720`；Win64 打包版启动；一局 3 回合实测；规则核心回归 | 编译 0 错误；PIE/打包版能进入标题、完成 3 回合、出终场结算；本页验收操作可重复 | **未执行**；本机当前无 UE。规则内核已独立编译并 234/234 通过；不得把内核通过当成 C2 通过 |
| 3 | 至少一种验收材料（可执行测试或 Agent 试玩含 rubric），两种更佳 | `bin/chroma_tests.exe`（源码 `tests/chroma_tests.cpp`）；`docs/AGENT_PLAYTEST.md`（中标后还可放 `agent/PLAYTEST.md`） | 运行 `bin/chroma_tests.exe`；检查 234 项结果与 9180 tick 整局输出；按文案执行 Agent 试玩并填 rubric | 测试程序退出码 0、`234 checks, 0 failed`；完整 bot 局 `steps=9180` 且两次摘要一致；Agent 18 条 rubric 有逐条记录 | **可执行测试已实测**；Agent rubric 为草案，实际试玩在中标后执行 |
| 4 | 每项验收对应原始需求，有明确达标条件 | 本矩阵；`docs/RULES.md` 的 R1–R14；`tests/chroma_tests.cpp` 的分组断言；`task/GAME_BRIEF.md` 的题目包要求 | 从客户 5 条逐条追到交付物和命令；从 R1–R14 逐条追到测试组/检查名 | 没有无法定位的验收项；每条达标条件是可通过/不通过，不是主观描述 | 规则 → 测试已覆盖（234 项）；UE 交付部分仍待中标后实机复验 |
| 5 | 附工程与素材来源及授权说明 | `docs/SOURCES_AND_LICENSES.md`、`LICENSE`、`LICENSE-DOCS.md`、`THIRD_PARTY_NOTICES.md` | 核对每类文件的来源；确认零第三方素材；核对授权是否覆盖 AI 训练/评测/改写；核对不包含客户/个人/生产数据 | 全部原创内容有明确许可；引擎与引擎内容不误标为本项目 MIT；无第三方/无权内容 | **当前原型已具备**；中标后补充 UE 工程内逐文件登记与未使用资产清单 |

## 用户方交付清单（中标后）

| 路径 | 内容 | 对应客户要求 |
| --- | --- | --- |
| `task/` | 原始需求、游戏 brief、解题者任务书、R1–R14 | 原始需求 |
| `starter/` | UE 5.4.4 C++ 最小可编译工程（标题/空场地/输入壳，TODO） | 起始工程 |
| `reference/` | UE 5.4.4 C++ 完整参考工程（同一 `chroma_core`） | 参考成品 |
| `runtime/` | UE/VS/SDK 版本、构建/运行/打包命令、1280×720 窗口、输入映射 | 可复现运行环境 |
| `tests/` | `chroma_tests.exe`、源码、构建命令、输出日志 | 可执行测试程序 |
| `agent/` | 45 分钟试玩方案、18 条是/否 rubric、记录模板 | Agent 试玩 |
| `evidence/` | 编译日志、PIE/打包启动截图、整局录屏、哈希清单 | 可核对证据 |
| `docs/` | 本矩阵、改版记录、AI 开发轨迹、试玩反馈、来源授权 | 加分项 / 合规 |

## 本机已执行命令（投标阶段）

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1
# or explicitly:
D:\mingw64\bin\g++.exe -std=c++17 -O2 -Wall -Wextra -Wpedantic -DCHROMA_TESTING `
  -static -static-libstdc++ -static-libgcc `
  -I src src\chroma_core.cpp tests\chroma_tests.cpp -o bin\chroma_tests.exe
.\bin\chroma_tests.exe
```

预期：退出码 0；`RESULT: 234 checks, 0 failed, 13 total groups`；`STATUS: PASS`。
完整 bot 局：`steps=9180`，输出 winner、四色总分和状态摘要（摘要以仓库 `evidence/test-run.txt` 的最终记录为准）。

## 判定边界

- 不把 `chroma_core` 的 234 项通过写成 UE 实机通过；C2 必须由 UE 编辑器/PIE 和打包版实机承担。
- 若中标后仍无法取得 UE 5.4.4 与 MSVC 环境，按平台流程报告，保留规则测试与来源材料；C1/C2 不记通过。不得用截图伪造、不得用别的引擎替代。
- 不包含：在线多人、账号、存档、手柄、移动端、3D 美术、配音/BGM、商业商店发布。它们是范围外，不影响五条验收本身。
