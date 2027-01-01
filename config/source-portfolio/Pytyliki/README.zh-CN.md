# Pytyliki

<p align="center"><strong>面向主机检测、限定范围性能测量与嵌入式 C 工作流的原生 C11 工作台。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/pytyliki-workstation-preview.svg" alt="Pytyliki Workbench 界面预览" width="100%"></p>

[![C11 CI](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml) [![Desktop build](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml) [![CodeQL](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml)

## 项目地图

[打开交互式项目地图](https://cdn.jsdelivr.net/gh/Ivan-VHS/Pytyliki@main/PROJECT_ATLAS.html) · [机器可读清单](project-atlas/atlas.json) · [地图构建与验证](tools/project_atlas.py)

## 项目简介

Pytyliki 将原生 C11 核心、主机检测工具、受限基准测试任务和 Windows 桌面工作台整合在一起。其 Embedded C 工作区可连接外部安装的工具链。

## 主要功能

- 读取 CPU 拓扑、内存和系统报告的 ISA 能力。
- 执行有界 CPU、内存及数值测量，并记录校验和。
- 将结果输出为版本化的 pytyliki.report.v1 JSON。
- 管理 Embedded C 项目、目标、构建和链接器内存报告。

## 构建与测试

需要 CMake 和 C11 编译器（GCC、Clang 或 MSVC）。

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
~~~

## 当前状态

Pytyliki Core 前端目前是范围受限的引导式解析器和类型检查器，尚不是原生编译器或运行时。Embedded MMIO/DMA 示例仅用于测试，不包含真实硬件编程器或驱动。测量结果只适用于实际测试的主机和运行条件。

**了解更多：**[架构](docs/ARCHITECTURE.md) · [功能边界](docs/FEATURES.md) · [Workbench 指南](docs/EMBEDDED_WORKBENCH_V1.md) · [发布版本](https://github.com/Ivan-VHS/Pytyliki/releases) · [许可证](LICENSE) · [贡献指南](CONTRIBUTING.md)
