# Duck — x86-64 实验性操作系统架构

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目采用统一的作品集视觉外壳，同时保留 DAK 内核、启动流程、原生系统与 MORA 的工程边界。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

**具有独立桌面与移动界面的实验性 x86_64 操作系统基础。**

**从第一性原理构建新操作系统——逐层推进，每一层都可验证。**

DAK 是一个面向 x86-64 的实验性操作系统项目。它明确区分四个不能混为一谈的部分：原生启动与内核基础、Reaper 策略契约、宿主操作系统上的原生应用，以及可重复构建的生态系统载荷。当前镜像证明的是经过验证的 Stage 1 启动路径，而不是完整的桌面操作系统。

[系统架构](docs/ARCHITECTURE.md) · [内核架构](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [实现状态](docs/IMPLEMENTATION_STATUS.md) · [可启动镜像](docs/BOOTABLE_IMAGE.md) · [原生路线图](docs/IMPLEMENTATION_ROADMAP.md) · [文档索引](docs/README.md)

![DAK 架构概览](assets/readme/dak-overview.svg)

## 系统一览

- **内核基础：** 基于 Limine 的 x86-64 Stage 1 验证 firmware handoff 和 Boot Info v1，初始化早期物理帧路径，分配并清零一个 4 KiB 帧，输出 `DAK_BOOT_OK stage=1` 后停止。
- **原生能力账本：** C11 实现提供绑定 generation 的资源授权、权限递减式委派、配额 escrow、可防重放的 reservation、子树撤销和 epoch 失效。这是已经实现的子系统，但不证明进程、syscall 或设备执行链已经完成。
- **Reaper 策略：** 确定性参考契约描述启动、内存、调度、有界 IPC、capability、服务生命周期及其他核心子系统策略。参考策略通过不等于内核原生执行。
- **Mora 桌面：** Qt 6 Widgets 原生宿主应用创建由宿主操作系统管理的窗口。它不是 kernel compositor，不是内核拥有的桌面，也不是当前 Stage 1 内核启动的用户会话。
- **宿主硬件适配器：** 可选的宿主原生组件涵盖 Windows GPU 遥测、有界设备控制、手柄输入、WASAPI 路由及部分 ONNX inference provider。它们运行在宿主应用中，而不是内核模式。
- **参考预览：** 本地浏览器演示用于查看 UI。它不是原生 compositor，浏览器代码也不会执行外部命令。

## 架构与权限边界

| 层 | 职责 | 当前边界 |
|---|---|---|
| Boot 与 kernel | Firmware handoff、Boot Info 验证、早期物理帧分配和底层机器状态 | 仅 Stage 1；内核在 user mode 前停止 |
| Reaper 策略 | 类型化契约、确定性决策和 conformance 用例 | Reference runtime；不产生隐式特权 effect |
| 原生宿主服务 | 宿主 OS 集成、应用窗口和可选设备适配器 | 在内核之外作为宿主应用运行 |
| Ecosystem payload | 固定版本的项目源码、文档、schema、声明和宿主工具 | 源码与工具分发物，不是内核可执行文件 |

内核是目标架构中唯一有权提交硬件可见系统状态的组件。策略决策本身不构成授权；准入、资源预留、原生 effect 执行与完成证据必须保持为独立阶段。

## 构建与验证

**基础要求：** ISO 工作流需要 Linux x86-64、CMake 3.21+、GCC/binutils，以及启动脚本列出的工具。虚拟启动验证需要 QEMU；UEFI 测试还需要 OVMF 镜像。Qt 6 Widgets 对原生宿主 Mora 桌面是可选项。

构建原生 C11 契约与测试目标：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

构建 Stage 1 ISO：

```sh
bash boot/build-iso.sh --work-dir build/dak-boot --output build/DAK-Stage1-x86_64.iso
```

运行 BIOS/UEFI QEMU smoke test（UEFI 时提供 OVMF 路径）：

```sh
bash boot/test-qemu.sh --iso build/DAK-Stage1-x86_64.iso
```

构建生态系统 preview 镜像：

```sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
```

每个脚本的准确参数都可通过 `--help` 查看；参见 [启动工具](boot/README.md) 和[可启动镜像证据](docs/BOOTABLE_IMAGE.md)。构建 ISO 本身不证明启动成功；必须通过对应的 QEMU gate。

## 尚未完成的部分

当前 Stage 1 内核不会启动进程、服务管理器、文件系统、用户模式、驱动 runtime 或 Mora 会话。以下内容仍待实现或资格验证：通用虚拟内存与地址空间管理、进程模型、syscall ABI、内核强制 capability 检查、scheduler 与 timer/IRQ 路径、设备/驱动隔离、存储、网络、图形/音频栈、安装器以及内核拥有的桌面会话。

Reaper 中 installer、package manager、updates 和 driver runtime 契约目前只产生 plan-only 决策。它们不会写入磁盘、安装软件包、加载驱动、修改 firmware、执行 DMA 或切换 boot slot。宿主环境执行不等于内核强制执行。

首要目标架构为 **x86-64 Intel/AMD**。Elbrus 保留为兼容路线；这不表示已有完整的 Elbrus backend、启动镜像或物理测试矩阵。本项目不声称已支持 Secure Boot、通过物理硬件资格验证或具备完整可安装桌面 OS。

## Mora 与生态系统 UI 图集

**当前桌面与移动端预览：**

![Duck 当前桌面 shell](assets/screenshots/dak-desktop.png)

![Duck 当前移动端 shell](assets/screenshots/dak-mobile.png)

下方的旧版浏览器界面仅作为历史参考，不代表当前桌面构建。

仓库包含此前浏览器桌面预览和四个联邦工作台的视觉素材。下方 `dak-*.webp` 图片明确属于**旧版浏览器预览截图**，并非新版 Qt 6 原生 Mora shell 的截图。当前原生 Mora shell 的已验证截图尚未提交到仓库，因此这里不会伪造或错误标注旧截图。

### 浏览器参考预览 — 旧版

![旧版 DAK 浏览器桌面预览](assets/readme/dak-desktop.webp)

![旧版 DAK launcher 预览](assets/readme/dak-launcher.webp)

![旧版 DAK 快速设置预览](assets/readme/dak-quick-settings.webp)

![旧版 DAK 应用窗口预览](assets/readme/dak-app-window.webp)

### 联邦工作台界面

以下是同伴项目应用的界面截图，它们作为宿主操作系统上的工具运行；它们不是内核窗口，也不证明 kernel-owned desktop session 已经存在。

![Reaper Studio 界面](projects/reaper/assets/screenshots/reaper-studio.png)

![Pytyliki 工作站界面](projects/pytyliki/assets/screenshots/pytyliki-workstation.png)

![OPlague 工作台界面](projects/oplague/assets/screenshots/oplague-workbench.png)

![VentuSample Studio 界面](projects/ventusample/assets/screenshots/ventusample-studio.png)

## 生态系统联邦

四个同伴项目通过 [联邦清单](federation/repositories.v1.json) 中的精确 Git commit 固定版本。它们保留独立的源码所有权、许可证与发布周期。

| 项目 | 角色 | 边界 |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | 系统语言与策略契约 | 原生编译器/backend 与特权执行仍不完整 |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | 处理器发现、有界测量和原生检查 | 宿主工作站；硬件发现只读 |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | 设备/驱动证据 | User-space 检查；不安装或执行驱动 |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | 程序化采样与离线音频处理 | 宿主侧离线音频工具 |

固定源码版本不转移所有权。分发时必须保留每个项目的许可证和声明。release payload 中的宿主二进制不是内核二进制。

## 项目导航

| 主题 | 规范文档 |
|---|---|
| 系统架构与职责 | [架构](docs/ARCHITECTURE.md) |
| 内核不变量和边界 | [内核架构 v2](docs/DAK_KERNEL_ARCHITECTURE_V2.md) |
| 当前实现证据 | [实现状态](docs/IMPLEMENTATION_STATUS.md) |
| Stage 1 构建与 QEMU 验证 | [可启动镜像](docs/BOOTABLE_IMAGE.md) · [启动工具](boot/README.md) |
| Reaper 策略与原生服务 | [系统服务 v1](docs/DAK_SYSTEM_SERVICES_V1.md) |
| 宿主原生桌面 | [DAK Desktop](docs/DAK_DESKTOP.md) |
| 桌面对象与 ABI | [DABI64 桌面契约](docs/DABI64_DESKTOP_HOST_V1.md) |
| 固定版本集成 | [Federation manifest](federation/repositories.v1.json) |
| 数学不变量 | [数学索引](math/README.md) |
| 架构决策 | [ADR](docs/adr/README.md) |

## 贡献与法律状态

修改架构、构建输入或接口前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)、[工程治理标准](docs/ENGINEERING_GOVERNANCE_V1.md) 和 [DEPENDENCIES.md](DEPENDENCIES.md)。安全漏洞请通过 [SECURITY.md](SECURITY.md) 报告。

**许可证状态：** DAK 仓库根目录没有 `LICENSE` 文件，也没有项目级统一许可证。公开可见不等于允许再分发。联邦项目保留各自许可证；不得改变其条款，也不得超出授权范围分发其材料。详见[许可证状态](docs/LICENSING_STATUS.md)。

## 新手资源

- [入门指南](GETTING_STARTED.zh-CN.md)
- [常见问题](FAQ.zh-CN.md)

## 仓库工程完整性
项目 0→100 验收地图见[工程完整性配置](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)。路径与工作流机器契约见[repository-completeness.v1.json](repository-completeness.v1.json)。运行 `python tools/verify_repository_completeness.py` 进行检查。
