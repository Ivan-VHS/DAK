# Duck

<p align="center"><strong>DUCK OS / MORA DESKTOP / 原生平台</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027</sub></p>

## 1. 🜏 本体契约

Duck 是 DAK 仓库中的操作系统项目：一个将内核、系统 ABI、用户空间服务和 Mora 桌面 shell 明确分层的原生平台。

## 2. ⚔️ 主权宣言

Duck 面向本地原生执行。启动固件、工具链、设备支持和部分主机功能仍是明确的平台依赖。仓库也会联邦同步上游源代码树；这不意味着这些上游应用已经成为原生内核模块。DAK 是仓库标识；操作系统名称是 Duck。

## BAV — 统一安全产品

BAV（Beelzebub AntiVirus）是 DAK 的统一安全产品，覆盖终端扫描、防火墙策略、原生安全事件、仓库审计和应用防护。Freestanding 内核链接了 IPv4/IPv6 无状态策略和 E1000 RX/TX 防火墙门控，但在合格 DMA/IOMMU provider 与 RX 轮询 worker 完成前，物理网卡仍保持 fail-closed。启动 VFS 已连接 open/write 检查和有界文件事件日志；DABI64 ELF 执行门控已单独编译，但尚未成为 Stage 1 的活动进程入口。进程级 broker 校验 PID/generation，并在调度器结束进程时撤销授权；BAV/Mora 的认证 IPC 尚未接通。.bav 验证接口在没有真实签名 provider、发布者信任库、解析字段与签名原文一致性验证以及持久 anti-rollback 状态时会 fail-closed。权限边界和证据类型仍保持区分。参见 [BAV 发布状态](docs/BAV_UNIFIED_RELEASE.md) 和 [内核集成说明](docs/BAV_KERNEL_INTEGRATION_V1.md)。


## 3. 🩸 血契规范

- 保持内核、ABI、用户空间服务和桌面 shell 分层。
- 特权操作必须经过明确的授权边界。
- 源代码联邦必须保留上游身份和许可证元数据。
- 模拟器证据不等于实体硬件证据。
- Mora 是统一桌面入口。

## 4. 🔮 Ω 阶段路线图

当前：内核/启动基础、原生平台契约和 Mora 桌面方向。下一阶段：可复现目标镜像、强化用户空间能力边界和经过测试的设备路径。Ω：形成可独立启动、具备统一原生应用平台的 Duck 系统；每个目标都必须有自己的验证证据。

## 5. ⚙️ 自举链

仓库按子系统使用对应工具链。联邦工具为 `tools/federate_repositories.py`；内核和启动构建取决于目标配置。不宣称单一 C89 种子或一条命令构建通用生产镜像。

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

## 6. 🛡️ 威胁模型矩阵

| 威胁面 | 控制 / 响应 | 边界 |
|---|---|---|
| 特权操作滥用 | 明确检查权限并限制操作范围。 | 主机侧测试不能认证已启动的内核。 |
| 上游源码漂移 | 在联邦元数据中记录上游 commit 和文件清单。 | 同步不转移第三方所有权。 |
| 启动目标 / 固件模式错误 | 记录目标配置、固件假设和镜像修订。 | 模拟器成功不等于实体设备认证。 |

## 7. 📐 一致性向量

一致性验证包括联邦 sync/status 测试和各子系统独立的构建/测试流程。核对目标架构、固件模式和精确镜像版本。没有实际目标启动测试，不宣称实体设备启动成功。

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

命令定义验证路径，并非固定通过率承诺。当前 CI 证据属于精确 commit。

## 8. 🗣️ 错误方言

保留错误的子系统来源：boot stage、kernel、ABI、service、Mora 或 federation tool。本文不宣称存在统一的内核数字错误体系。

保留子系统、操作、输入上下文、原生错误详情和恢复步骤。若项目没有公布统一数字错误体系，不要虚构。

## 9. 🧬 ABI / 类型代数

Duck 提供原生版本化平台契约；DABI 和子系统接口是明确的 ABI 边界。Mora 消费用户空间/应用契约。`federation/repositories.v4.json` 记录源项目身份，而非统一 runtime ABI。

## 10. ⏳ 时间锚点

- **Anchor date:** 2026-12-28
- **Baseline commit:** `5c09a29fce3d55ebe8611d750870b4ac0832b102`
- **Git tree object:** `d9f8f284b366ba8bbdb418744e98633703f90cff`
- **Digest semantics:** native Git object ID; not SHA-3 or a release signature.

Git commit 和 tree ID 标识本次改版所依据的精确基线。它们是原生 Git 对象标识，不是虚构的 SHA-3 摘要，也不证明发行版已签名。

## 11. 🎭 美学原型

Dark Architect / Mora Signal：黑、白和克制的黄色是产品配色；严格网格、低视觉噪声、直接启动入口和清晰的权限状态。Sovereign README 是编辑风格，不要求所有应用都换肤。

## 12. 🔄 生态共生

Source portfolio 将 Pytyliki、Reaper、OPlague、VentuSample、Kaskad、SAM、Potreby 和 DIND 作为普通跟踪源代码树联邦管理。Kungen 被排除。除非真实原生移植证明，否则 Reaper 等项目仍是用户空间应用。

## 13. 🪦 反模式墓园

不把操作系统命名为 DAK。不静默提升权限。文档化 source portfolio 模式不使用 submodule pointers。不把联邦源代码树等同于内核功能。不把模拟器截图当作实体启动证据。

## 14. 📜 许可证即契约

本仓库原始内容未授予通用再利用许可。相关权利仍属于各自权利人。第三方组件继续受其自身许可证和声明约束。未经权利人单独书面许可，不得复制、修改、发布或再分发原始内容。

## 15. ✍️ 作者签名

仓库所有者 / 维护者标识：`Ivan-VHS`。本文不声明个人 GPG 指纹。请通过 GitHub 元数据验证提交签名。

**Maintainer seal:** Ivan-VHS · DAK · Sovereign Edition 2027

---

<p align="center"><sub>Cold clarity. Explicit boundaries. Verifiable claims.</sub></p>
