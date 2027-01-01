# VentuSample

<p align="center"><strong>确定性采样创作与多轨音频制作。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/uiux/concept-board.svg" alt="VentuSample 视觉概念板" width="100%"></p>
<p align="center"><sub>产品概念预览；当前实现状态请以仓库文档为准。</sub></p>

## 项目简介

VentuSample 将程序化采样生成器与音频工作站结合，专注于可重复的离线音频生成、多轨编排、路由和导出。

## 主要功能

- 根据限定参数和记录的随机种子生成采样素材。
- 编排 WAV 音频片段、备用录音、音轨、总线和发送。
- 通过离线渲染流程混音并导出 PCM16 WAV。
- 查看音频电平并管理受支持的输入/输出设备。

## 构建与测试

便携式 CMake 配置用于构建核心，不要求桌面工作站：

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## 当前状态

Qt 工作站使用独立的桌面构建配置。可选 VST3 托管依赖 Steinberg 官方 SDK。音频制作与 DSP 的项目归属保持在 VentuSample。

**了解更多：**[架构文档](docs/) · [视觉图谱](docs/visual-atlas/IDENTITY.md) · [发布版本](https://github.com/Ivan-VHS/VentuSample/releases) · [许可证](LICENSE)
