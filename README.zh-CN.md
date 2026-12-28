# DAK

<p align="center"><strong>拥有原生桌面与系统工具生态的操作系统项目。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/dak-desktop.png" alt="DAK 桌面截图" width="100%"></p>

## 项目简介

DAK 汇集启动与内核开发、原生系统接口、用户空间服务和 Mora 桌面体验。浏览器与移动端界面用于支持更广泛的平台工作。

## 一个统一应用

DAK 是唯一的操作系统产品，Mora 是唯一的桌面与应用入口。11 个外部项目作为源码模块保存在同一个 DAK 仓库中，并以 Mora 内部工作区的形式打开：Reaper、Pytyliki、OPlague、VentuSample、Kaskad、SAM、Potreby、DIND、Kungen、Noi 和 Builder-UPT。它们不是各自独立的桌面 Shell。每个模块仍保留自己的许可证和运行边界；导入的代码不会自动构建或执行。

## 主要方向

- 启动、内核、内存和系统服务基础。
- 原生接口与版本化平台契约。
- Mora 桌面 Shell 和应用界面。
- 开发工具、打包与集成工作流。

## 开始探索

建议先阅读架构和仓库目录图，再选择具体构建目标。运行浏览器桌面预览：

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

## 当前状态

DAK 仍在积极开发中。启动、内核、桌面和主机运行组件的成熟度各不相同；硬件支持与已验证的启动路径按目标单独记录，不会仅凭源码存在就视为已完成。

**了解更多：**[架构](ARCHITECTURE.md) · [仓库地图](docs/REPO_MAP.md) · [文档](docs/) · [发布版本](https://github.com/Ivan-VHS/DAK/releases) · [许可证](LICENSE)
