# Duck — 实验性 x86_64 操作系统

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目采用统一的作品集视觉外壳，同时保留 DAK 内核、启动流程、原生系统与 MORA 的工程边界。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 作品集采用统一的视觉外壳；每个产品自身的用途、技术边界、成熟度与身份仍是首要准则。

**具有独立桌面与移动界面的实验性 x86_64 操作系统基础。**

**仓库：** `Ivan-VHS/DAK`

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

<p align="center"><img src="assets/readme/hero-banner-dark.svg" alt="Duck operating system and Mora desktop project banner" width="100%"></p>
<p align="center"><sub>Project identity artwork. See the implementation status and build lanes below for the current kernel maturity.</sub></p>

Duck 以可追踪的系统架构为目标，而不是把互不相关的工具简单堆在一起。名为 `DAK` 的仓库是实验性 x86_64 启动路径、内核基础、原生接口、分阶段服务、系统工具以及 **Mora** 桌面外壳的统一集成树。

## 项目内容

- **启动与内核基础：** 验证 Limine 启动交接、设置早期机器状态、验证内存映射、早期物理页帧分配、分页基础，以及串口/帧缓冲诊断。
- **原生系统契约：** 版本化 ABI、boot、driver、service、package 和 capability 接口，包括 DABI64 边界。
- **三个受限内核核心：** Platform Core、Execution & Trust Core 和 Device & I/O Fabric 组织 55 个子系统的所有权注册表。
- **用户空间基础：** 服务初始化、监督、IPC、遥测、恢复和更新接口。
- **Mora 桌面：** 基于 Qt 6 / C++20 的主机原生外壳，包含应用目录、工作区、状态面板、dock 和统一视觉语言。
- **项目联邦：** 通过明确的职责和集成契约管理第一方应用与工作台。

子系统注册表描述的是所有权和依赖关系，并不代表其中每个子系统都已完成或通过真实硬件验证。

## 架构概览

```text
BIOS / UEFI
    |
Limine 启动路径
    |
已验证的启动交接
    |
Duck x86_64 内核基础
    |
DABI64 + 版本化原生契约
    |
用户空间服务与系统工具
    |
Mora 桌面外壳与应用
```

内核、服务、应用和主机工具属于不同的信任域和权限域。声明一个接口或通过主机测试，并不等于内核已经在运行时执行相应的安全控制。

## 构建与验证

不同目标使用不同验证路径。不要把某一组测试通过当成整个操作系统已完成的证明。

**Mora 浏览器 / 主机界面测试** — Node.js 18+：

```sh
npm test
```

**原生契约与 C11 测试目标** — CMake 3.21+ 和 C11 编译器：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

**早期原生内核与服务目标** — 对应的 Clang/LLD 工具链：

```sh
make -C native kernel initramfs test services-test
make -C native compat-test
```

当前原生启动路径是实验性的 Stage 1 基础，并非完整的进程内核或可日常使用的桌面操作系统。

## Mora — 桌面体验

Mora 是 Duck 的统一桌面外壳和会话中心。当前主机原生界面包含应用目录、工作区、中央工作区、状态面板、dock、快速设置和应用面板。视觉体系采用黑色结构、白色内容和黄色焦点/操作强调色。

主机原生外壳和浏览器预览属于展示界面，并不能证明内核已经拥有完整图形会话。

## 工程原则

- 缺少、过期、格式错误或无法验证的 capability 数据一律默认拒绝。
- 对长度、范围、数量、偏移、超时、队列深度和资源预算设置边界。
- 将策略决策与已完成的原生操作分离。
- 缩小权限范围：内核负责强制执行，用户空间负责协调，桌面负责呈现。
- 明确设计恢复、健康检查、有界重试和回滚。
- 准确标记成熟度：specified、implemented、tested、integrated 或 release-verified。

## 源码导航

- [系统架构](ARCHITECTURE.md)
- [快速入门](GETTING_STARTED.md)
- [可启动镜像指南](docs/BOOTABLE_IMAGE.md)
- [实现状态](docs/IMPLEMENTATION_STATUS.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [三核心内核地图](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [仓库联邦](docs/REPOSITORY_FEDERATION.md)
- [依赖项](DEPENDENCIES.md)
- [贡献指南](CONTRIBUTING.md) · [安全政策](SECURITY.md) · [授权说明](LICENSING_AND_COLLABORATION.md)

## 搜索关键词

Duck 操作系统 · 实验性 x86_64 OS · C11 内核 · Limine 引导程序 · DABI64 ABI · 原生系统服务 · 内核架构 · Mora 桌面外壳 · 操作系统研究
