![Ivan-VHS / DAK — Duck OS 基础工程](assets/ivan-vhs-brand.svg)

# DAK

**Duck OS 从一条可验证的启动边界开始。**

DAK 是 Duck OS 的工程仓库：一个以小步、可检查层次构建的 x86_64 系统基础。它连接经过测试的 Stage 1 启动路径、基于 Reaper 的策略契约、原生宿主桌面应用和联邦式源码构建流程，同时明确区分内核、宿主应用与示意性的浏览器预览。

**适用人群：** 希望跟踪真实启动基础逐步发展的系统开发者和操作系统研究人员，而不是把原型误认为已经完成的日常操作系统。

**标志性流程：** `启动 → 验证 → 扩展`

- 验证 Limine 交接和 Boot Info v1，为 0–31 号异常向量建立 IDT 项，并分配早期 4 KiB 物理页帧。
- 在 QEMU BIOS 与 UEFI 环境中测试明确声明的 x86_64 启动配置。
- 将宿主桌面功能、参考策略契约和未来内核服务，与 Stage 1 当前真正执行的内容清楚区分。

[启动基础](boot/) · [实现状态](docs/IMPLEMENTATION_STATUS.md) · [固定依赖](DEPENDENCIES.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

---

## 实现状态与证据

目前已验证的内核范围是 x86_64 Stage 1 启动路径：验证 Limine 引导交接和 Boot Info v1、安装 CPU 异常向量 0–31 的 IDT 条目、使用单调分配器分配 4 KiB 物理帧，并通过 QEMU BIOS/UEFI 启动检查。这是启动基础，并非可供使用的内核会话。

基于 Qt 6 Widgets 的桌面端是运行在当前宿主操作系统中的原生应用；Stage 1 内核尚不能启动它。Reaper 策略契约属于参考层，尚未由内核强制执行。浏览器预览仅用于展示界面概念，并不是内核合成器。

| 领域 | 状态 | 边界 |
|---|---|---|
| x86_64 Stage 1 启动、Boot Info 验证、异常 IDT 和初始物理帧分配 | `DONE` | 仅在声明的 QEMU BIOS/UEFI 配置中验证；不代表通过物理硬件认证 |
| Qt 6 宿主桌面、Reaper 策略契约和联邦工具链 | `PARTIAL` | 宿主/参考层，不是内核拥有的用户会话，也不是内核原生策略执行 |
| 进程隔离、调度器、syscall ABI、页表、文件系统、驱动加载、网络和持久用户会话 | `MISSING` | 当前内核阶段尚未提供 |

`DONE` 要求已有交付代码及相关验证。`PARTIAL` 表示仅交付了明确限定的部分。`STUB` 表示占位实现，`MISSING` 表示仓库中不存在，`DEPRECATED` 表示已被替代。详见[实现状态](docs/IMPLEMENTATION_STATUS.md)、[启动镜像说明](docs/BOOTABLE_IMAGE.md)和[固定依赖](DEPENDENCIES.md)。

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

~~~sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

Qt 6 Widgets 为可选依赖；未检测到时将跳过桌面目标。

## 探索 DAK

[系统文档](docs/README.md) · [DAK Desktop](docs/DAK_DESKTOP.md) · [架构资料](docs/) · [启动基础](boot/) · [源码联邦清单](federation/repositories.v1.json)

[浏览器参考预览](desktop/demo/index.html)可在本地启动。它用于展示界面概念，并不是内核合成器。

## DAK 的工程原则

先构建基础，再打造外观。策略与执行分离。宿主桌面与内核分离。每一项能力都必须通过明确契约和可重复验证来证明。

贡献前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [DEPENDENCIES.md](DEPENDENCIES.md)。DAK 尚未选择根项目许可证；对外分发前必须添加 LICENSE。

