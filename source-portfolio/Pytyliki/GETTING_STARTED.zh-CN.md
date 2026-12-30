# Pytyliki — 入门指南

面向新用户和贡献者的简明上手指南。

## 1. 项目用途

Pytyliki 是一套基于 C11 的处理器诊断与可重复测量工具。它读取处理器和内存信息，运行有界的 CPU、内存及数值工作负载，并将结果记录为带版本的 JSON 格式 pytyliki.report.v1。受支持的 Workbench 由原生 CLI 后端和 Python/Tk 桌面界面组成。

**重要边界：**硬件检查仅执行只读操作。Pytyliki 不会更改时钟频率、电压、CPU 亲和性、调度策略、固件或设备状态。能力报告不代表每条列出的指令都实际执行过；基准测试结果也不是通用硬件排名。

## 2. 环境要求

- CMake 3.16 或更高版本。
- C11 编译器：GCC、Clang 或 MSVC。
- Git。
- 桌面 Workbench 需要 Python 3.10+ 和 Tkinter。
- 当前发布的独立桌面安装包以 Windows 为目标平台。

## 3. 构建 Workbench 原生后端

Windows / MSVC：

~~~powershell
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release --target pytyliki-workbench-cli
.\build\Release\pytyliki-workbench-cli.exe --profile --json
~~~

Linux / GCC 或 Clang：

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --target pytyliki-workbench-cli
./build/pytyliki-workbench-cli --profile --json
~~~

## 4. 首次运行测量

获取只读主机配置：

~~~sh
pytyliki-workbench-cli --profile --json
~~~

运行有界测量套件（重复次数必须为 1 到 10）：

~~~sh
pytyliki-workbench-cli --suite --repeat 3 --json
~~~

在 Windows 上，如果命令不在 PATH 中，请使用 build/Release/ 目录下的可执行文件。比较结果时，请同时记录主机、构建配置、工作负载和重复次数。测量套件包含预热阶段，并输出校验和。

## 5. 启动桌面 Workbench

安装带 Tkinter 的 Python 3.10+，然后从源码目录启动界面：

~~~sh
python desktop/pytyliki_desktop.py
~~~

Windows 独立版本请访问 [GitHub Releases](https://github.com/Ivan-VHS/Pytyliki/releases)。

## 6. 后续阅读

请阅读[首次构建与结果解读](docs/ONBOARDING.md)、[架构](docs/ARCHITECTURE.md)、[功能矩阵](docs/FEATURES.md)以及[安全与信任边界](docs/SECURITY_AND_TRUST_BOUNDARIES.md)。修改代码前请先阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 首次贡献检查清单

1. 创建独立功能分支。
2. 保持主机检查只读，并确保工作负载有明确上限。
3. 为修改的行为添加或更新测试。
4. 运行相应构建和测试。
5. 在 pull request 中注明操作系统、编译器、命令和可复现结果。
