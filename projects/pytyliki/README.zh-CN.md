# Pytyliki

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

[![C11 CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Pytyliki/ci.yml?branch=main&label=C11%20CI)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml) [![Windows build](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Pytyliki/desktop-build.yml?branch=main&label=Windows%20build)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml) [![MIT](https://img.shields.io/github/license/Ivan-VHS/Pytyliki)](LICENSE)

<p align="center"><img src="assets/readme/dashboard.svg" alt="Pytyliki 项目概览" width="100%"></p>

Pytyliki 是一套本地处理器系统工具，基于有界 C11 核心和可移植命令行工具。

**范围：**处理器与文件盘点、受限本地分析和诊断报告。硬件发现仅执行只读操作；应用不会更改操作系统调度、CPU 亲和性、频率、电压或固件。

## 功能

- CPU 拓扑、ISA 与内存信息；受限 CPU/内存测量及工作负载分区示例。
- 性能分析数据导入、分析、折叠堆栈和 SVG 火焰图。
- 源码诊断、QCS 语法检查以及 MCU FLASH/SRAM 参考估算。
- 版本化 C ABI，以及包含来源和限制信息的结构化报告。

详细资料：[功能](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md) · [基准统计](docs/BENCHMARK_STATISTICS.md) · [Embedded C](docs/EMBEDDED_C.md) · [QCS](docs/QCS_NATIVE.md)。

## 构建与测试

旧版 Win32 工作站界面已退役；C11 核心与 CLI 仍保持可移植。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

首次检查：

```sh
./build/pytyliki --profile
./build/pytyliki --suite
./build/pytyliki --partition 10000 8 256
./build/pytyliki-metrics --demo
```

## 规格与集成

- [文档索引](docs/README.md) · [发布流程](docs/RELEASE.md) · [报告格式](docs/REPORT_ENVELOPE.md)
- [Reaper 集成](docs/REAPER_INTEGRATION.md) — 可选的 CI 策略检查，不是应用运行时依赖。
- [生态共享标准](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/SHARED_STANDARDS.md)

[贡献指南](CONTRIBUTING.md) · [安全策略](SECURITY.md) · [MIT 许可证](LICENSE)
