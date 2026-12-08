#  Dak — Reaper 优先的操作系统项目

<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS — DAK" width="100%"></p>

**从第一性原理构建新操作系统——逐层推进，每一层都可验证。**

DAK 是一个以 Reaper 为核心的操作系统工程项目，探索如何将内核、策略语言、桌面环境与本地优先工具设计为同一架构中彼此协作的部分。

项目将 x86_64 启动基础、基于 Reaper 的参考策略契约和原生桌面应用结合起来。核心理念是工程透明：每一层都有明确职责，每一个边界都清晰可见，原型不会被包装成已经完成的子系统。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="assets/readme/dakos-overview.svg" alt="Dak system architecture overview" width="100%"></p>

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [策略状态](policy/POLICY_STATUS.md) · [仓库分区](docs/REPOSITORY_ZONING.md) · [32 software types](docs/DAK_SOFTWARE_TAXONOMY_V1.md)

## 同一套架构，明确区分不同阶段

DAK 是实验性的系统基础，目前还不是可供日常使用的完整操作系统。当前内核阶段尚未提供进程隔离、调度器、系统调用 ABI、文件系统、驱动加载、网络或持久用户会话。桌面应用和浏览器预览与可启动内核相互独立。这种区分是刻意的：架构通过可验证的层次推进，而不是依靠超前于实现的宣传。

Dak 是一个以 Reaper 为优先的实验性操作系统项目。当前工作刻意分为内核启动基础、Reaper 策略契约和面向主机操作系统的 Mora 原生桌面应用三个独立方向。

**环境要求：** CMake、C++ 工具链、Qt 6 Widgets，以及构建文档中列出的依赖项。

- x86_64 Stage 1 路径验证 Limine 固件交接和 Boot Info v1，分配早期 4 KiB 物理帧，输出 DAK_BOOT_OK stage=1 后停机。QEMU BIOS 与 UEFI 检查均已通过。
- Reaper 提供参考策略契约路线，包括 40 项 Core Subsystem MVP 契约。内核原生强制执行仍待实现。
- Mora 具有基于 Qt 6 Widgets 的本机桌面应用，窗口由主机操作系统管理，并带有本地应用目录。Stage 1 内核不会启动它。
- mora/index.html 保留为浏览器参考预览。它不是原生合成器，也不是内核桌面。

## 系统结构图

~~~mermaid
flowchart TB
  subgraph BOOT["x86_64 Stage 1 — QEMU verified"]
    L["Limine handoff"] --> B["Boot Info v1"]
    B --> F["Early 4 KiB frame"]
    F --> M["Serial marker / halt"]
  end
  subgraph POLICY["Reaper policy contracts"]
    R["Reference contracts"] --> T["Contract tests"]
    T -.-> N["Native enforcement pending"]
  end
  subgraph HOST["Mora host desktop — separate from kernel"]
    Q["Qt 6 Widgets"] --> W["Host-managed windows"]
    H["Browser reference preview"]
  end
  BOOT -.->|"desktop integration pending"| HOST
~~~

## 构建原生 Mora

发布镜像构建面向 Linux x86_64，需要 Git/子模块、GCC/G++、CMake、作为构建工具的 Python 3、Node.js 22、Qt 6 Widgets、xorriso、curl、tar、QEMU 和 OVMF。

~~~sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target dakos_mora_native --parallel
ctest --test-dir build/mora-native --output-on-failure
~~~

Qt 桌面目标为可选项；未检测到 Qt 6 Widgets 时将跳过。Mora 作为宿主操作系统的原生应用运行，不由 Stage 1 内核启动。

## 浏览器参考预览

Linux:
~~~sh
./scripts/run-mora.sh
npm test
~~~
Windows PowerShell:
~~~powershell
.\scripts\run-mora.ps1
npm test
~~~

浏览器外壳仅用于参考展示，并非原生合成器，也不代表已与内核集成。

## 构建发布镜像

~~~sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/Dak-Release-x86_64.iso
~~~

发布管线验证仓库固定版本，运行项目构建和测试，生成 SHA-256 清单并组装 BIOS/UEFI 混合 ISO。该 ISO 是源码与工具预览，不是完整可安装操作系统。

## 内核状态与后续层

| Layer | Status |
|---|---|
| x86-64 Stage 1 启动与 Boot Info 验证 | 进程隔离和用户进程 |
| 向量 0–31 的异常 IDT 项 | 调度器和 syscall ABI |
| 4 KiB 物理帧的引导分配 | 完整页表与内存管理服务 |
| QEMU BIOS/UEFI 启动检查 | 文件系统、驱动加载和网络 |
| Host 原生 Qt 桌面与策略参考契约 | 内核管理的桌面会话和可日用 OS |

**DAK 目前还不是日常使用的操作系统。** Host 桌面、浏览器预览和策略规范不能被描述为内核能力。当前证据和未完成工作见[实现状态记录](docs/IMPLEMENTATION_STATUS.md)。

## 构建并验证 Stage 1

在 Linux x86-64 上安装 CMake 3.21+、C11 工具链、Make、binutils、curl、tar、xorriso 和 sha256sum。该 preset 不会把 Qt 桌面依赖带入内核构建。

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host --parallel 2
ctest --preset dak-stage1-tests
cmake --build --preset dak-stage1-iso --parallel 2
```

要验证 BIOS 和 UEFI 启动，请先安装 QEMU 与 OVMF：

```sh
boot/test-qemu.sh \
  --iso build/dak-stage1/DAK-Stage1-x86_64.iso \
  --ovmf-code /path/to/OVMF_CODE.fd \
  --ovmf-vars /path/to/OVMF_VARS.fd
```

QEMU runner 会检查 BIOS 和 OVMF UEFI 串口标记。不提供 OVMF 参数时只运行 BIOS 检查。固件路径和测试边界见[启动指南](docs/BOOTABLE_IMAGE.md)。契约成熟度见[策略状态登记表](policy/POLICY_STATUS.md)。

## 构建 host 桌面

需要 CMake 和 C++ 工具链。Qt 6 Widgets 是可选组件；如果不可用，CMake 会输出 `STATUS` 消息，并且不会注册 `dak_desktop_native` 目标。

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

Qt 6 Widgets 为可选依赖；未检测到时将跳过桌面目标。

## 探索 DAK

[系统文档](docs/README.md) · [DAK Desktop](docs/DAK_DESKTOP.md) · [架构资料](docs/) · [启动基础](boot/README.md) · [源码联邦清单](federation/repositories.v1.json)

[浏览器参考预览](desktop/demo/index.html)可在本地启动。它用于展示界面概念，并不是内核合成器。

## DAK 的工程原则

先构建基础，再打造外观。策略与执行分离。宿主桌面与内核分离。每一项能力都必须通过明确契约和可重复验证来证明。

**能运行用户应用或驱动吗？** 当前内核阶段还不能。进程、syscall、文件系统和驱动服务仍待实现。

## 参与贡献

修改前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。安全问题请按 [SECURITY.md](SECURITY.md) 的流程报告。构建输入和 host 要求见 [DEPENDENCIES.md](DEPENDENCIES.md)。

**许可证状态：** 尚未选定项目根许可证。请勿假设本仓库已获准对外再分发。详情见[许可状态说明](docs/LICENSING_STATUS.md)。
