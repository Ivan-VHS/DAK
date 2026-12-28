# Duck

<p align="center"><strong>Duck 原生操作系统，配备 Mora 桌面 shell 和联邦式系统工具生态。</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="assets/screenshots/dak-desktop.png" alt="Duck desktop environment" width="100%"></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/DAK@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## 平台概览

Duck 是在 DAK 仓库中开发的操作系统。仓库整合启动与内核基础、原生系统接口、用户空间服务、能力管理、Mora 桌面 shell 以及项目联邦工具。产品名称是 Duck；DAK 是仓库标识。Mora 是统一的图形 shell，也是桌面体验的主要入口。

## 核心领域

- 启动、内核、内存管理和系统服务基础；每个目标的成熟度单独记录。
- 面向用户空间组件的原生接口和带版本的平台契约。
- Mora 桌面 shell 与应用界面构成统一环境。
- 按需补全用户空间能力，并明确权限检查和回滚边界。
- 将源项目组合物化到 `source-portfolio/`，以普通跟踪文件保存，而不是 Git 子模块指针。
- 联邦元数据记录上游修订版本、对象格式、许可证和文件清单。

## 源代码组合

当前源代码组合包含八个上游项目，均以普通文件保存：Pytyliki、Reaper、OPlague、VentuSample、Kaskad、SAM、Potreby 和 DIND。Kungen 不包含在其中。源提交和文件清单记录在 `federation/repositories.v4.json`。存在某个源代码树，并不表示其完整应用已经成为内核功能，也不证明每项集成都能在运行时工作。

## 架构与职责分离

Duck 是操作系统平台，Mora 是其桌面 shell。内核职责、特权操作、用户空间服务和桌面应用必须保持分层。带版本的接口定义组件之间的通信。能力补全按需执行，并必须保留明确的权限检查、有限执行和回滚机制。联邦工具将上游源代码树同步到仓库，但不会将其转换为子模块指针。

安全的平台工作流程从目标配置和明确的层级边界开始。内核和特权代码比普通用户空间工具需要更严格的审查。桌面 shell 应通过稳定且带版本的契约进行交互，而不是直接访问特权内部实现。联邦同步更新应便于审查，并能够追溯到具体的上游提交。

## 仓库联邦

源代码树保存在 `source-portfolio/` 中，作为普通跟踪文件，包括隐藏模块、工作流、测试、文档和资源。联邦清单记录源项目身份。此工作流不包含转换为子模块。

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

## 构建与验证联邦同步

- 记录目标架构、启动方式、固件模式和工具链。
- 在系统级测试前，先运行相关组件测试。
- 区分模拟器证据与实体硬件测试。
- 同步后验证联邦状态和上游修订元数据。
- 对任何可能改变系统状态的操作审查权限、错误处理和回滚机制。

## 成熟度与硬件支持

Duck 仍在积极开发中。启动、内核、桌面和主机运行组件具有不同成熟度；支持的硬件和已完成的启动路径按目标分别记录，不能仅凭源代码存在就推断支持。主机单元测试成功并不证明内核能在物理设备上启动。联邦源代码树也不会自动成为原生内核子系统。用户空间能力补全不授权任意特权操作。

Duck 是一个持续演进的操作系统项目。启动支持、硬件兼容性和桌面行为都取决于具体目标；在做部署决策前，请查阅相关文档和测试证据。

## 可靠性与证据

启动和硬件验证证据必须关联到准确目标、固件设置、工具链和镜像修订版本。模拟器结果应与实体设备结果分开记录。联邦同步时比较记录的上游提交、对象清单和许可证元数据；不得静默覆盖本地修改，也不能不检查状态就声称同步成功。桌面截图是展示素材，不是 compositor 或驱动加速已实现的证据。

系统级操作可能导致机器无法启动或数据暴露。实验性启动路径应使用可丢弃目标或备份。不要仅仅因为桌面界面上出现了某个控件就执行特权修改。签名密钥和固件凭据必须保存在仓库之外。物化上游项目时，应检查第三方源代码许可证并保留署名。

## 参与贡献

保持内核、ABI、服务、桌面和源代码联邦之间的职责分离。为平台契约和失败/回滚路径添加测试。启动支持或硬件假设变化时，同步更新目标文档。不要提交固件二进制、私钥、依赖特定机器的磁盘镜像、本地构建目录或未经许可的第三方材料。说明实际测试的目标，并区分模拟器、主机测试和实体设备验证。

## 文档

[架构](ARCHITECTURE.md) · [仓库联邦](docs/REPOSITORY_FEDERATION.md) · [运行时能力补全](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [仓库地图](docs/REPO_MAP.md) · [Duck 双启动安装器](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [文档](docs/) · [发行版本](https://github.com/Ivan-VHS/DAK/releases) · [许可证](LICENSE) · [许可与协作](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>Duck OS · Mora desktop · Native platform contracts · Four-language documentation</sub></p>
