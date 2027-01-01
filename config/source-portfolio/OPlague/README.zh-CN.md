# OPlague

<p align="center"><strong>Windows 设备、驱动程序与驱动包检查工作台。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/uiux/oplague-ecosystem-workbench-preview.svg" alt="OPlague Workbench 概念预览" width="100%"></p>

## 项目简介

OPlague 在统一工作台中检查 Windows 设备、驱动包及相关证据。它将只读发现与范围明确、由用户确认的系统更改分开处理。

## 主要功能

- 检查设备和驱动包元数据。
- 审阅证据并准备受限的变更计划。
- 对支持的设备操作执行明确确认与更改后验证。
- 保持 OPL 与 OPLAG 语言及工具链边界清晰。

## 项目检查

~~~sh
make check
~~~

## 安全与状态

设备清单默认只读。受支持的设备或 Driver Store 更改需要已提升权限的 Windows 会话、明确选择目标、用户确认和结果验证。元数据匹配不等于兼容性认证。

**了解更多：**[文档](docs/) · [架构](docs/ARCHITECTURE.md) · [安全策略](SECURITY.md) · [发布版本](https://github.com/Ivan-VHS/OPlague/releases) · [许可证](LICENSE)
