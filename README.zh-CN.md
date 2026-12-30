# DAK：原生操作系统项目

> DAK 是一个操作系统工程项目，以 C11 内核基础、原生系统契约和 Mora 桌面环境为核心。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

## 项目概览

DAK 将底层系统基础与面向用户的桌面环境整合到同一个 OS 项目中。仓库包含 C11 启动和内核基础、内存与子系统契约、原生服务和驱动、应用集成以及 Mora 桌面外壳。

## 主要部分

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

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [LICENSE](LICENSE)。
