# DAK：原生操作系统项目

> DAK 是一个操作系统工程项目，以 C11 内核基础、原生系统契约和 Mora 桌面环境为核心。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

## 项目概览

DAK 将底层系统基础与面向用户的桌面环境整合到同一个 OS 项目中。仓库包含 C11 启动和内核基础、内存与子系统契约、原生服务和驱动、应用集成以及 Mora 桌面外壳。

## 主要部分

## BAV — 统一安全产品

BAV（Beelzebub AntiVirus）是 DAK 的统一安全产品，覆盖终端扫描、防火墙策略、原生安全事件、仓库审计和应用防护。Freestanding 内核链接了 IPv4/IPv6 无状态策略和 E1000 RX/TX 防火墙门控，但在合格 DMA/IOMMU provider 与 RX 轮询 worker 完成前，物理网卡仍保持 fail-closed。启动 VFS 已连接 open/write 检查和有界文件事件日志；DABI64 ELF 执行门控已单独编译，但尚未成为 Stage 1 的活动进程入口。进程级 broker 校验 PID/generation，并在调度器结束进程时撤销授权；BAV/Mora 的认证 IPC 尚未接通。.bav 验证接口在没有真实签名 provider、发布者信任库、解析字段与签名原文一致性验证以及持久 anti-rollback 状态时会 fail-closed。权限边界和证据类型仍保持区分。参见 [BAV 发布状态](docs/BAV_UNIFIED_RELEASE.md) 和 [内核集成说明](docs/BAV_KERNEL_INTEGRATION_V1.md)。


## 3. 🩸 血契规范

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

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [LICENSE](LICENSE)。
