# 证据索引（投标阶段）

| 文件 | 内容 | 复现 |
| --- | --- | --- |
| `build.txt` | 编译器、构建命令、退出码（0；`-Wall -Wextra -Wpedantic` 无输出） | 运行 `tools/run_tests.ps1` |
| `test-run.txt` | 234 项检查、13 组、完整 bot 对局、退出码 | `bin/chroma_tests.exe` |
| `environment.txt` | 本机 OS/编译器/资源/UE 探测结果 | 见文件内说明 |
| `clean-clone.txt` | 从公开仓库干净克隆后重跑测试（commit `5d50aa75...`，退出码 0） | 见文件内命令 |

当前证据只覆盖规则内核与测试程序。**UE 编译、PIE、打包、截图、Agent 实玩尚未执行**；它们属于中标后交付与证据，见 `../docs/ACCEPTANCE_MATRIX.md`。
