# Duck OS（仓库：DAK）— 入门指南

本指南介绍实验性 x86_64 操作系统基础，以及运行在宿主操作系统上的界面层。

## 1. 首先理解系统分层

Duck 包含多个独立的工程层：

- **内核与启动路径：**实验性的 x86_64 早期启动流程和底层原生契约。
- **MORA 桌面：**运行在宿主操作系统上的原生 Qt 应用。
- **浏览器桌面：**用于体验界面的本地 Web shell。
- **移动界面：**位于 mobile-dak/ 的浏览器 PWA。

桌面应用、浏览器 shell 和 PWA 并不能证明内核已经提供完整用户会话。当前文档描述的早期启动路径会验证启动元数据、初始化已实现的早期结构、输出诊断信息，然后停止；它还不是完整的可安装操作系统。

## 2. 环境要求

要求取决于具体层：

- 浏览器 shell：Python 3 和现代浏览器。
- 浏览器 shell 测试：Node.js 18+。
- 原生契约：CMake 3.21+ 和 C11 编译器。
- 内核镜像：Clang、LLD、Python 3 和 Make。
- 原生桌面：Qt 6 及构建文档中指定的平台工具链。

## 3. 预览浏览器桌面

在仓库根目录执行：

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

打开 http://127.0.0.1:4173/desktop/。按 Ctrl+C 停止服务器。

## 4. 预览移动 PWA

在仓库根目录启动服务器：

~~~sh
python -m http.server 8000
~~~

打开 http://localhost:8000/mobile-dak/。安装 service worker 需要 HTTPS 或 localhost。可使用浏览器的 Add to Home Screen 操作安装 PWA shell。

## 5. 运行现有检查

浏览器 shell 测试：

~~~sh
npm test
~~~

原生内核和服务目标：

~~~sh
make -C native kernel initramfs test
~~~

根目录原生契约库：

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

这些命令只构建和测试仓库中已描述的目标，并不会让实验性内核变成完整操作系统。

## 6. 后续阅读

请阅读 [Implementation Status](docs/IMPLEMENTATION_STATUS.md)、[内核架构](docs/DAK_KERNEL_ARCHITECTURE_V2.md)、[可启动镜像指南](docs/BOOTABLE_IMAGE.md)、[MORA 桌面](docs/DAK_DESKTOP.md)和[移动 shell](mobile-dak/README.md)。

## 首次贡献检查清单

将内核修改与宿主界面修改分开。注明修改层、构建目标、通过的测试，以及使用的硬件或模拟器。不要根据浏览器或 Qt 预览推断内核权限能力。
