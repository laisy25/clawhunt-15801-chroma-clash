# 第三方组件与许可

本项目**没有**第三方图片、字体文件、音频、图标、插件、数据或网络依赖。全部游戏规则、测试、文档与数值均为本次原创。

## 1. GCC 运行时（测试程序二进制）

`bin/chroma_tests.exe` 由 MinGW-w64 g++ 8.1.0 以 `-static` 构建，静态链接了 GCC 运行时库（libstdc++、libgcc）。这些运行时文件按 **GNU GPL v3 + GCC Runtime Library Exception 3.1** 提供；本项目自有源代码仍按 MIT 提供。

- 许可全文：`licenses/GPL-3.0.txt`
- 运行时例外：`licenses/GCC-RUNTIME-EXCEPTION-3.1.txt`

GCC Runtime Library Exception 允许将编译产物按你选择的条款分发；本项目不修改 GCC 运行时。`bin/chroma_tests.exe` 可独立运行（仅依赖 Windows 的 `KERNEL32.dll`、`msvcrt.dll`），不需要安装 MinGW。

构建源码用的 g++ 工具链本身不随仓库分发；重新编译需要 g++ 8+ 或兼容的 C++17 编译器。

## 2. Unreal Engine（中标后，不随本仓库分发）

- 本项目目标引擎为 **Unreal Engine 5.4.4**；引擎、编辑器、引擎自带字体/内容按 **Epic Games EULA** 获取和使用，不在本仓库中分发。
- 本项目不复制引擎源代码或引擎内容包，不使用 Marketplace/Quixel/第三方素材。
- 本仓库当前阶段不含 UE 工程或 UE 代码；中标后新增的 UE 工程同样只使用原创代码与引擎自带字体/Canvas 图元。
- 客户对引擎本体/引擎内容的使用须遵守 Epic EULA；本项目的 MIT/CC BY 4.0 授权仅覆盖本项目原创内容。

## 3. 工具链

- MinGW-w64 g++ 8.1.0（Windows）：仅用于投标期规则内核和测试编译，不随仓库分发。
- 记录工具链版本是为了复现测试；不构成对工具链的再许可。
