# VentuSample — 入门指南

本指南介绍如何开始使用确定性的离线音频生成。

## 1. VentuSample 的用途

VentuSample 根据明确指定的 seed、风格配置和有界参数生成可重复的 loop、chop、beat 和制作素材。便携式引擎由 C11 DSP 组件和 C++20 核心组成。安装 Qt 6 后，还可以构建原生桌面工作站。

当前文档定义的音频契约是**离线渲染**。仓库并未声称提供实时 DAW 引擎、实时录音、VST/AU host、云服务或硬件音频驱动。

## 2. 环境要求

- CMake 3.21 或更高版本。
- C11 和 C++20 编译器。
- Git。
- 可选桌面工作站需要 Qt 6 Widgets。

## 3. 构建便携式核心

此配置不需要 Qt：

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## 4. 构建 Qt 工作站

安装 Qt 6 Widgets 后：

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

如果 CMake 未检测到 Qt，仍可构建便携式核心，但不会生成桌面可执行程序。

## 5. 创建第一个制作会话

选择 seed、风格配置和有界参数。可以从 examples/hip-hop-presets/ 中选择一个预置配置：

- east-coast-pocket-93.json
- boom-bap-crate-88.json
- g-unit-knock-93.json
- golden-era-chop-90.json

这些 preset 是参数配方，不是音频录音或第三方 sample pack。请将 seed 和 preset 版本与导出文件一起保存，以便重现会话。

引擎支持受限的 PCM16 WAV 输入、四片切片、半音重采样、离线处理、分析，以及带 pack manifest 的 PCM16 WAV 导出。请遵守 README 中的输入限制。

## 6. 启动桌面应用

使用 VENTU_BUILD_DESKTOP=ON 构建项目，然后通过构建系统启动生成的桌面目标。Windows 安装包请参阅 [GitHub Releases](https://github.com/Ivan-VHS/VentuSample/releases)。

## 7. 后续阅读

请参阅[架构](docs/ARCHITECTURE.md)、[功能矩阵](docs/FEATURES.md)、[CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md)、[Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)和[preset 集合](examples/hip-hop-presets/README.md)。

## 首次贡献检查清单

在承诺确定性行为的地方保持渲染可重复；限制输入大小和处理参数；增加重复性测试。没有实现并验证对应路径前，不要声称支持实时处理或插件托管。
