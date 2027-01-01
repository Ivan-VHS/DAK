<!-- DAK README · 简体中文 · top-tier repository identity v1 -->
<div align="center">
<img src="config/assets/readme/DAK-overview.svg" alt="DAK operating system overview — vector artwork" width="100%" />
<img src="config/assets/readme/dak-overview.svg" alt="DAK kernel and service architecture overview" width="100%" />
<img src="docs/design-system/native-views-2027/dak-application-atlas.svg" alt="DAK application atlas" width="100%" />

# DAK — 实验性 x86_64 操作系统

**可追溯的内核基础、原生系统契约与 Mora 桌面外壳。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64 architecture" />
<img src="https://img.shields.io/badge/Kernel-C11-d4af37?style=for-the-badge" alt="C11 kernel foundation" />
<img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop shell" />
</div>

## 项目概览

DAK 是一项操作系统工程项目，围绕实验性 x86_64 启动路径、C11 内核基础、版本化原生接口、分阶段用户空间服务、系统工具和 Mora 桌面外壳组织。本仓库是这些组件的规范集成树。

## 系统能力

- 实验性启动基础：验证 Limine 控制权交接、机器状态、内存映射、早期页帧分配、分页基础及串口/帧缓冲诊断。
- 版本化 DABI64，以及启动、驱动、服务、软件包和能力接口。
- 三个内核责任域：Platform Core、Execution & Trust Core、Device & I/O Fabric。
- 分阶段用户空间服务启动、监督、IPC、遥测、恢复与更新接口。
- 基于 Qt 6 / C++20 的 Mora 桌面外壳，提供应用目录、工作区、状态面板和 Dock。
- 由 Reaper `.rpr` 应用层负责系统策略、软件包/镜像清单、兼容性决策与跨仓库工作流。

## 启动与服务架构

```text
BIOS / UEFI → Limine → 已验证的控制权交接 → DAK 内核 → DABI64 → 用户空间服务 → Mora 与应用。
```

## 快速开始与验证

主机侧检查使用 npm、CMake 3.21+ 和支持 C11 的编译器。独立内核目标使用已配置的原生工具链，包括 Clang/LLD。请从仓库根目录运行命令。

```bash
npm test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
make -C native kernel initramfs test services-test
make -C native compat-test
```

## 实现状态

原生启动路径仍是实验性 Stage 1 基础。主机端构建成功或契约测试通过，并不代表已具备完整可启动且支持桌面的操作系统。内核、用户空间和桌面成熟度分别跟踪；当前证据请参阅实现状态文档。

## 架构职责

内核和平台适配器保持原生实现。Reaper 通过版本化 DABI64 与原生契约负责系统策略和用户空间服务编排。Mora 是桌面外壳，不能替代经过验证的内核或服务实现。

## 文档

- [Architecture](docs/ARCHITECTURE_2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Repository federation](docs/REPOSITORY_FEDERATION.md)
- [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## 主机与原生检查

Host tests and native freestanding targets are separate verification lanes. Passing one lane does not certify the others; retain the relevant build and test output with each implementation claim.

## 参与贡献与许可

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). DAK maturity claims are limited to documented and tested implementation slices.</sub>
