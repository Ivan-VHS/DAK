# OPlague — 入门指南

本指南介绍如何管理 Windows 设备与驱动程序，并进行软件包检查和证据采集。

## 1. OPlague 的用途

OPlague 收集 Windows Plug-and-Play 设备信息，检查驱动程序包，比较硬件标识符并生成带来源记录的证据报告。桌面程序还提供独立的设备与 Driver Store 管理选项卡。

检查流程本身不会修改系统。管理操作通过独立的 Windows 事务完成：精确目标、限时计划、键入式确认、已提升权限的 Windows 会话、包/签名检查、前后状态验证和本地审计。OPlague 不会自动提权。

当前管理后端仅支持 Windows。离线软件包和已保存报告的工作流可在受支持的主机上运行。

## 2. 环境要求

- Python 3.10+：用于 Python Workbench 和工具。
- Rust 1.85+ 与 Cargo：用于 Rust workspace。
- Windows：用于实时 PnP 盘点以及设备/驱动管理。

## 3. 启动 Python Workbench

在仓库根目录运行：

~~~sh
python oplague_app.py
~~~

管理选项卡支持：
- 启用、禁用或重启一个选定的 PnP 设备；
- 将已签名 INF 包加入 Driver Store；
- 为一个证据匹配候选设备安装/更新签名驱动包；
- 移除未使用且非启动关键的 OEM Driver Store 包；
- 查看最近事务并执行受支持的回滚。

更改系统状态前，请关闭 OPlague 并明确选择“以管理员身份运行”。应用不会静默请求或获取提升权限。每项操作都会显示目标和警告，然后要求输入确认短语。更改期间显示、网络或输入设备可能暂时不可用。

驱动安装/更新遵循 Windows 的驱动排序，可能影响其他匹配该包的设备。OPlague 会在批准前警告此限制，不会声称硬件 ID 候选列表就是 Windows 完整排序引擎。

## 4. 检查软件包

检查 UDRV 软件包：

~~~sh
python tools/udrv_inspector.py path/to/package.udrv --json
~~~

请检查输入来源、解析器警告、签名元数据、哈希以及未知字段。硬件 ID 匹配仅表示候选关系，需要人工复核，并不等于完整兼容性结论。哈希用于标识字节内容，不是发布者签名。

## 5. 尝试 OPL 示例

先检查 inspection plan，再运行：

~~~sh
python -m oplague.lang check examples/config-audit.opl
python -m oplague.lang run examples/config-audit.opl
~~~

受支持的 OPL 流程具有类型约束、资源边界和 workspace 限制，不是任意主机代码执行环境，也不能发起设备写入。

## 6. 运行测试并构建 Rust workspace

~~~sh
python -m unittest discover -s tests -v
cargo build --workspace
cargo test --workspace
cargo run -p oplague-desktop
~~~

Slint 桌面程序是独立的 Rust 应用层；不要假设它已经覆盖 Python 的全部管理与检查流程。

## 7. 后续阅读

请先阅读[文档索引](docs/README.md)、[架构](docs/ARCHITECTURE.md)、[功能矩阵](docs/FEATURES.md)、[设备与驱动事务架构](docs/DRIVER_TRANSACTION_ARCHITECTURE_V1.md)和[OPL 语言](docs/OPL_LANGUAGE_V1.md)。

## 首次贡献检查清单

保持软件包解析的边界，并在报告中保留数据来源。为异常输入增加测试；所有系统更改都应通过事务服务完成。不要把检查流程或 OPL plan 变成隐式驱动安装或执行流程。
