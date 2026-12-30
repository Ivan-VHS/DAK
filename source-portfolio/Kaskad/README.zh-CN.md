# Kaskad

<p align="center"><strong>数学研究资料库与 K3 位值系统。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/kaskad-live-site.png" alt="Kaskad 数学研究网站预览" width="100%"></p>

## 项目简介

Kaskad 将数学研究组织为可追溯的定义、假设、命题、证明、反例和可复现计算证据，同时开发 K3 位值记数法及相关工具。

## 主要内容

- 带稳定标识符和依赖关系的结构化研究记录。
- 明确区分假设、命题、证明材料与反例。
- 在适用范围内提供精确算术和有限计算支持。
- 面向读者的研究出版物与可浏览的网站。

## 预览网站

~~~sh
python -m http.server 8080 --directory site
~~~

然后访问 http://localhost:8080。

## 研究严谨性

计算可以检查有限情形或支持某项观察，但不能替代数学证明。猜想、估计和已证明结果始终保持不同的状态。

**了解更多：**[研究资料库](book/) · [文档](docs/) · [K3 软件包](https://pypi.org/project/kaskad-k3/) · [发布版本](https://github.com/Ivan-VHS/Kaskad/releases) · [许可证](LICENSE)
