<div align="center">
<img src="assets/readme/DAK-overview.svg" alt="Duck operating system overview — vector artwork" width="100%" />

# Duck — 实验性 x86_64 操作系统

**可追踪的内核基础、原生系统契约与 Mora 桌面环境。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64" /> <img src="https://img.shields.io/badge/Kernel-C11-f0c94a?style=for-the-badge" alt="C11" /> <img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop" /> <img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>


Duck 是一项操作系统工程，围绕实验性 x86_64 引导路径、C11 内核基础、版本化原生接口、分阶段用户态服务、系统工具以及 **Mora** 桌面环境构建。DAK 仓库是这些组件的主集成树。

## 系统组件

- **启动基础：**验证 Limine 引导交接、设置机器状态、检查内存映射、早期帧分配、分页基础以及串口/帧缓冲诊断。
- **原生契约：**DABI64，以及用于引导、驱动、服务、软件包和能力的版本化接口。
- **内核组织：**Platform Core、Execution & Trust Core 与 Device & I/O Fabric 共同组织 55 个子系统的职责注册表。
- **用户态：**分阶段服务启动、监督、IPC、遥测、恢复与更新接口。
- **Mora 桌面：**基于 Qt 6 / C++20 的 Shell，提供应用目录、工作区、状态面板与 Dock。
- **仓库联邦：**通过显式契约连接第一方应用。

## 架构概览

BIOS / UEFI → Limine → 已验证的引导交接 → Duck 内核 → DABI64 → 用户态服务 → Mora 与应用

<img src="assets/readme/dak-architecture-loop.gif" alt="Duck 内核与服务架构动画" width="100%" />

## 构建与验证

请分别验证浏览器/Mora 主机界面、原生契约和实验性独立内核目标。

```sh
npm test

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure

make -C native kernel initramfs test services-test
make -C native compat-test
```

CMake 目标要求 CMake 3.21+ 和支持 C11 的编译器。内核目标使用已配置的原生工具链，包括 Clang/LLD。

## 实现状态

原生启动路径仍处于实验性 Stage 1 基础阶段。主机端构建成功或契约测试通过，并不代表已经具备完整可启动且支持桌面的操作系统。内核、用户态和桌面环境的成熟度分别跟踪。

## 文档

- [架构](ARCHITECTURE.md)
- [实现状态](docs/IMPLEMENTATION_STATUS.md)
- [可启动镜像指南](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [仓库联邦](docs/REPOSITORY_FEDERATION.md)
- [三核心内核图](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [集成标准](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## 项目维护者

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [许可证](LICENSE)

<img src="design-system/native-views-2027/dak-application-atlas.svg" alt="Duck 应用图谱 — 可缩放矢量图" width="100%" />
