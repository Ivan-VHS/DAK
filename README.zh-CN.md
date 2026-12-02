![Ivan-VHS / DAK](assets/ivan-vhs-brand.svg)

# DAK

**可验证的 x86-64 操作系统基础。**

DAK 是一个以明确、可测试层次构建的实验性操作系统基础项目。当前内核里程碑是真正的 Stage 1 启动路径：验证固件交接、早期异常处理和物理内存帧分配，并在 QEMU BIOS 与 UEFI 配置中进行测试。

**适合：** 希望看到真实实现证据的系统程序员、内核开发者和操作系统研究者，而不是寻找现成桌面操作系统的用户。

**核心流程：** `启动 → 验证 → 扩展`

[启动指南](docs/BOOTABLE_IMAGE.md) · [内核状态](docs/IMPLEMENTATION_STATUS.md) · [架构文档](docs/README.md) · [依赖项](DEPENDENCIES.md) · [安全策略](SECURITY.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [策略状态](policy/POLICY_STATUS.md) · [仓库分区](docs/REPOSITORY_ZONING.md) · [32 software types](docs/DAK_SOFTWARE_TAXONOMY_V1.md)

---

## DAK 当前能做什么

- **启动已验证的内核阶段。** x86-64 Stage 1 路径验证 Limine 交接和 Boot Info v1，安装向量 0–31 的异常 IDT 项，并分配早期 4 KiB 物理帧。
- **测试启动流程。** 在 QEMU 中测试声明的 BIOS 和 UEFI 配置。
- **定义系统策略。** Reaper 契约描述计划中的子系统行为；内核原生执行仍是独立工作。
- **提供 host 侧桌面界面。** Qt 6 Widgets 桌面是运行在当前操作系统中的原生应用，并非由 Stage 1 内核启动。
- **明确区分视觉预览。** 浏览器演示用于展示界面概念，不是内核合成器，也不提供实时硬件遥测。

## 实现边界

| 当前已有 | 当前内核阶段尚未提供 |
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

需要 CMake、C++ 工具链和 Qt 6 Widgets。

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
```

Qt 6 Widgets 不可用时会跳过可选桌面目标。内核镜像与 QEMU 流程见[启动指南](docs/BOOTABLE_IMAGE.md)。

## 架构

DAK 将四个领域分开管理：内核启动与执行、host 应用、版本化策略契约，以及可复现的源码和构建输入。[系统文档](docs/README.md)与[生态关系图](federation/repositories.v1.json)记录接口和依赖。

## 常见问题

**DAK 能启动吗？** 当前 x86-64 Stage 1 镜像已在声明的 QEMU BIOS 和 UEFI 配置中通过验证。这不代表完整的 OS 会话。

**DAK 已有可用桌面吗？** Qt 桌面是 host 应用，内核尚不能启动它。

**能运行用户应用或驱动吗？** 当前内核阶段还不能。进程、syscall、文件系统和驱动服务仍待实现。

## 参与贡献

修改前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。安全问题请按 [SECURITY.md](SECURITY.md) 的流程报告。构建输入和 host 要求见 [DEPENDENCIES.md](DEPENDENCIES.md)。

**许可证状态：** 尚未选定项目根许可证。请勿假设本仓库已获准对外再分发。
