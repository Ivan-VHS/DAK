# DAK

**从第一性原理构建新操作系统——逐层推进，每一层都可验证。**

DAK 是一个以 Reaper 为核心的操作系统工程项目，探索如何将内核、策略语言、桌面环境与本地优先工具设计为同一架构中彼此协作的部分。

项目将 x86_64 启动基础、基于 Reaper 的参考策略契约和原生桌面应用结合起来。核心理念是工程透明：每一层都有明确职责，每一个边界都清晰可见，原型不会被包装成已经完成的子系统。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## 分层构建系统

- **真实的启动基础。** x86_64 Stage 1 路径验证 Limine 固件交接与 Boot Info v1，分配早期 4 KiB 内存帧，并完成当前启动阶段。该路径通过 QEMU BIOS 与 UEFI 配置进行验证。
- **Reaper 策略架构。** 参考契约层定义了 40 项 Core Subsystem MVP 策略契约。由内核原生执行这些策略属于独立的后续工程阶段。
- **原生桌面界面。** 基于 Qt 6 Widgets 的 DAK Desktop 提供由宿主操作系统管理的窗口和本地应用目录。它作为宿主应用运行，目前并非由 Stage 1 内核启动。
- **浏览器参考预览。** 本地交互式演示用于探索桌面概念，其中的资源与设备数值为示意数据，并非实时系统遥测。
- **联邦式工具链。** 固定来源的依赖与明确的构建步骤连接项目生态，同时保留组件来源与边界。

## 同一套架构，明确区分不同阶段

DAK 是实验性的系统基础，目前还不是可供日常使用的完整操作系统。当前内核阶段尚未提供进程隔离、调度器、系统调用 ABI、文件系统、驱动加载、网络或持久用户会话。桌面应用和浏览器预览与可启动内核相互独立。这种区分是刻意的：架构通过可验证的层次推进，而不是依靠超前于实现的宣传。

## 构建原生桌面

**环境要求：** CMake、C++ 工具链、Qt 6 Widgets，以及构建文档中列出的依赖项。

| 当前已有 | 当前内核阶段尚未提供 |
|---|---|
| x86-64 Stage 1 启动与 Boot Info 验证 | 进程隔离和用户进程 |
| 向量 0–31 的异常 IDT 项 | 调度器和 syscall ABI |
| 4 KiB 物理帧的引导分配 | 完整页表与内存管理服务 |
| QEMU BIOS/UEFI 启动检查 | 文件系统、驱动加载和网络 |
| Host 原生 Qt 桌面与策略参考契约 | 内核管理的桌面会话和可日用 OS |

**DAK 目前还不是日常使用的操作系统。** Host 桌面、浏览器预览和策略规范不能被描述为内核能力。当前证据和未完成工作见[实现状态记录](docs/IMPLEMENTATION_STATUS.md)。

## 构建 host 桌面

需要 CMake 和 C++ 工具链。Qt 6 Widgets 是可选组件；如果不可用，CMake 会输出 `STATUS` 消息，并且不会注册 `dak_desktop_native` 目标。

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

Qt 6 Widgets 为可选依赖；未检测到时将跳过桌面目标。

## 探索 DAK

[系统文档](docs/README.md) · [DAK Desktop](docs/DAK_DESKTOP.md) · [架构资料](docs/) · [启动基础](boot/README.md) · [源码联邦清单](federation/repositories.v1.json)

[浏览器参考预览](desktop/demo/index.html)可在本地启动。它用于展示界面概念，并不是内核合成器。

## DAK 的工程原则

先构建基础，再打造外观。策略与执行分离。宿主桌面与内核分离。每一项能力都必须通过明确契约和可重复验证来证明。

**能运行用户应用或驱动吗？** 当前内核阶段还不能。进程、syscall、文件系统和驱动服务仍待实现。

## 参与贡献

修改前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。安全问题请按 [SECURITY.md](SECURITY.md) 的流程报告。构建输入和 host 要求见 [DEPENDENCIES.md](DEPENDENCIES.md)。

**许可证状态：** 尚未选定项目根许可证。请勿假设本仓库已获准对外再分发。详情见[许可状态说明](docs/LICENSING_STATUS.md)。
