# DAK

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目采用统一的作品集视觉外壳，同时保留 DAK 内核、启动流程、原生系统与 MORA 的工程边界。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

**具有独立桌面与移动界面的实验性 x86_64 操作系统基础。**

DAK 将内核启动基础、原生系统契约、host-native MORA 桌面、浏览器界面和移动 PWA 作为不同工程层推进。拥有 shell 并不代表内核已经提供完整的用户会话或移动操作系统。

[![CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

## 系统层

| 层 | 当前范围 | 边界 |
|---|---|---|
| x86_64 boot path | Limine handoff、Boot Info validation、早期帧分配和串口诊断 | 实验性早期启动，不提供完整用户会话 |
| Native contracts | Boot metadata、memory invariants、descriptor tables、event journal 和 C API | 已测试库不等于完整 kernel service |
| MORA host desktop | 原生 Qt 6 desktop/workbench | 运行于 host OS，而不是 DAK 内核 compositor |
| Browser desktop | 本地 web shell 与应用面板 | 不启动内核，也不执行特权操作 |
| Mobile shell | mobile-dak/ 下的 touch-first PWA | PWA 基础，不是 native mobile OS 或 Android ROM |
| Reaper policy | 版本化系统策略 reference contracts | reference runtime 不等于 native kernel enforcement |

## 运行浏览器桌面

需要 Python 3。在仓库根目录运行：

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

打开 [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/)。使用 Ctrl+C 停止服务器。

可选的本地 newsroom service 可单独启动：

~~~sh
PYTHONPATH=native/services python -m duckos_services news serve
~~~

该服务读取 RSS/Atom feeds 并维护本地 cache。即使不启动服务，浏览器桌面也可使用；它不应编造缺失的新闻内容。

## 运行移动 PWA

~~~sh
python -m http.server 8000
~~~

在手机或电脑浏览器中打开 http://localhost:8000/mobile-dak/。安装 service worker 需要 HTTPS 或 localhost。使用浏览器的 Add to Home Screen 操作安装 PWA shell。

PWA 提供触控导航、应用搜索、本地外观设置、reduced-motion、web app manifest 和静态资源离线缓存。它不会执行主机进程。

## 构建与测试

Browser shell（Node.js 18+）：

~~~sh
npm test
~~~

实验性 native kernel 和 service targets（Clang、LLD、Python 3、Make）：

~~~sh
make -C native kernel initramfs test
~~~

Root native contract libraries（CMake 3.21+ 和 C11 compiler）：

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Host-native Qt desktop 与内核分开构建。Qt 模块和平台要求请查看 desktop build 文档。

## 内核状态

早期 boot path 会验证 boot information、初始化早期结构、执行当前已实现的内存操作、输出诊断，然后停止。它尚未启动完整 user-space session。

除非 implementation status 和测试明确确认，否则不要将进程隔离、完整 scheduler、syscall execution、完整 virtual-memory/page-table lifecycle、VFS、文件系统驱动、设备枚举、native networking、通用驱动加载或完整 graphics stack 视为已完成的内核能力。

## 仓库结构

| 路径 | 职责 |
|---|---|
| kernel/ | 早期内核源码与 boot path |
| foundation/ | Boot metadata 和底层契约 |
| native/ | Native kernel、initramfs、服务与工具 |
| desktop/ | 浏览器 reference desktop |
| desktop-native/ | Host-native Qt desktop |
| mobile-dak/ | Mobile PWA 与集成脚手架 |
| projects/ | 集成项目源码 |
| docs/ | 架构、实现状态和发布记录 |

## 文档与许可

- [架构](docs/ARCHITECTURE.md)
- [内核架构](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [实现状态](docs/IMPLEMENTATION_STATUS.md)
- [实现路线图](docs/IMPLEMENTATION_ROADMAP.md)
- [可启动镜像指南](docs/BOOTABLE_IMAGE.md)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Mobile shell](mobile-dak/README.md)
- [Native platform](native/README.md)
- [贡献指南](CONTRIBUTING.md) · [安全策略](SECURITY.md)

DAK 的许可状态和第三方 notices 见 [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md)。不要假设所有内置组件采用相同的再分发条款。

## 新手资源

- [入门指南](GETTING_STARTED.zh-CN.md)
- [常见问题](FAQ.zh-CN.md)
