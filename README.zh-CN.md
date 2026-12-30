# Duck — x86-64 实验性操作系统架构

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

## 项目概览

DAK 将底层系统基础与面向用户的桌面环境整合到同一个 OS 项目中。仓库包含 C11 启动和内核基础、内存与子系统契约、原生服务和驱动、应用集成以及 Mora 桌面外壳。

## 一个统一应用

DAK 是唯一的操作系统产品，Mora 是唯一的桌面与应用入口。11 个外部项目作为源码模块保存在同一个 DAK 仓库中，并以 Mora 内部工作区的形式打开：Reaper、Pytyliki、OPlague、VentuSample、Kaskad、SAM、Potreby、DIND、Kungen、Noi 和 Builder-UPT。它们不是各自独立的桌面 Shell。每个模块仍保留自己的许可证和运行边界；导入的代码不会自动构建或执行。

## 主要方向

- 启动元数据、内核不变量和子系统注册。
- 用于内存分配、中断描述符和系统接口的 C11 基础库。
- 原生 ABI、软件包、服务和驱动集成。
- Mora：共享桌面外壳和应用入口。
- 在操作系统仓库中维护的应用与平台组件。

## 当前开发状态

DAK 是一个持续开发中的操作系统代码库。CMake 基础目标构建成功，并不等同于完整可启动的操作系统发行版。硬件支持、内核服务、图形、驱动和完整桌面堆栈都需要根据各自的实现与集成状态进行判断。

## 构建原生基础部分

需要 CMake 3.21 或更高版本，以及 C11 编译器。

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

这些命令构建并测试已配置的原生基础目标；它们并不表示已经生成完整的可安装操作系统镜像。

## 架构与设计

- [Mora 设计系统](MORA_DESIGN_SYSTEM.md)
- [架构](ARCHITECTURE.md)
- [项目层级](project-hierarchy.v1.json)
- [快速入门](GETTING_STARTED.md)

## 参与和许可证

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
