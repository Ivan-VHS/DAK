# DAK OS Component Catalog v1

**Owner:** Ivan-VHS/DAK  
**Policy language:** Reaper (.rpr)  
**Input inventory:** complete component list supplied for this change  
**Catalog schema:** `dak.os.component-catalog.v1`  
**Status:** Reaper reference policy and catalog implementation; native subsystem providers remain separately qualified.

## Purpose and architecture

This increment converts the supplied Windows/macOS/Linux-oriented OS checklist into a stable DAK-owned component registry. Reaper implements the catalog API, integrity checks, read-only lookup, action admission policy and a bounded service lifecycle state machine.

The catalog deliberately separates three things:

1. **Inventory:** a named component exists in the supplied reference list.
2. **Policy:** a Reaper contract can validate a descriptor or decide whether an action may be routed to a provider.
3. **Native implementation:** a kernel subsystem, trusted service, driver, compositor or host adapter actually performs the operation.

A `catalogued` record means only the first condition. It does not claim that DAK already has the native provider, that a device is supported, or that a privileged operation can run.

## Allocation domains

The 1853 source entries are assigned to twenty functional domains. Domain records carry a layer and the expected owner/provider boundary.

| Domain | Layer | Intended owner |
|---|---|---|
| `ui.shell` — Оболочка рабочего стола | `ui` | `host-shell-renderer` |
| `ui.windowing` — Оконная система и компоновка | `ui` | `host-window-manager` |
| `ui.controls` — Общие элементы управления | `ui` | `host-widget-toolkit` |
| `files.storage` — Файлы, каталоги и тома | `storage` | `native-filesystem-provider` |
| `settings.personalization` — Настройки и персонализация | `user-space` | `native-settings-provider` |
| `identity.accounts` — Пользователи и аутентификация | `identity` | `native-identity-provider` |
| `security.privacy` — Безопасность и конфиденциальность | `security` | `trusted-security-provider` |
| `kernel.architecture` — Ядро и системная архитектура | `kernel` | `kernel-implementation` |
| `runtime.processes` — Процессы, службы и мониторинг | `runtime` | `process-service-provider` |
| `hardware.devices` — Оборудование и драйверы | `device` | `device-manager-driver-abi` |
| `network.connectivity` — Сеть и соединения | `network` | `native-network-provider` |
| `power.energy` — Питание и энергоуправление | `power` | `platform-power-provider` |
| `display.graphics` — Дисплей и графика | `graphics` | `native-compositor-provider` |
| `accessibility.input` — Доступность и устройства ввода | `accessibility` | `input-accessibility-provider` |
| `applications.packages` — Приложения и пакеты | `user-space` | `application-package-manager` |
| `backup.recovery` — Резервирование и восстановление | `recovery` | `backup-recovery-provider` |
| `developer.terminal` — Терминал и автоматизация | `user-space` | `terminal-command-provider` |
| `virtualization.compatibility` — Виртуализация и совместимость | `runtime` | `hypervisor-compatibility-provider` |
| `media.printing` — Мультимедиа, печать и захват | `media` | `media-print-provider` |
| `system.administration` — Системное администрирование и диагностика | `system-service` | `trusted-admin-provider` |

The source inventory is preserved as individual records with the stable shape:

`[component_id, domain_id, platform, source_label, maturity]`

IDs use the deterministic sequence `dak.os.component.NNNN`, following the supplied list order. Platform is one of `shared`, `windows`, `macos` or `linux`. The platform tag identifies an explicit source-specific feature; `shared` means that the supplied label is not tied to one of those operating systems.

## Source-derived distribution

- `ui.shell`: 0
- `ui.windowing`: 0
- `ui.controls`: 1
- `files.storage`: 250
- `settings.personalization`: 445
- `identity.accounts`: 40
- `security.privacy`: 132
- `kernel.architecture`: 39
- `runtime.processes`: 114
- `hardware.devices`: 73
- `network.connectivity`: 115
- `power.energy`: 41
- `display.graphics`: 102
- `accessibility.input`: 90
- `applications.packages`: 79
- `backup.recovery`: 49
- `developer.terminal`: 62
- `virtualization.compatibility`: 27
- `media.printing`: 78
- `system.administration`: 33

Platform tags: `shared` 1706 · `windows` 60 · `macos` 40 · `linux` 47.

Platform tagging is descriptive inventory metadata, not a promise of compatibility with Windows, macOS or Linux binaries and APIs.

## Reaper API

Source module: `policy/specs/system/os_component_catalog_v1.rpr`

- `os_component_catalog()` returns all 1853 five-field records.
- `os_component_domains()` returns domain metadata: ID, display title, layer and intended provider.
- `os_component_find_by_id(id)` and `os_component_find_by_name(name)` perform exact lookups.
- `os_component_by_domain(id)` and `os_component_by_platform(tag)` return filtered records.
- `os_component_domain_counts()` and `os_component_platform_counts()` return deterministic summaries.
- `os_component_catalog_valid()` verifies record shapes, domain references, platform tags, maturity labels and ID uniqueness.
- `os_action_admit(...)` provides effect admission decisions. It does not execute the operation or grant a capability.
- `os_service_transition_valid(from, to)` validates the declared service lifecycle without starting or stopping a real process.

Example:

```rpr
import "os_component_catalog_v1.rpr" as os

make files := os["os_component_by_domain"]("files.storage")
make desktop := os["os_component_find_by_name"]("Рабочий стол")
emit size(files)
emit desktop
```

## Security boundaries

The action policy follows least authority:

- inspection requires `os.inspect`;
- user preference changes require current-user scope, exact owner match and `os.user.write`;
- machine-scope operations require explicit confirmation, `system.admin` and an action-specific `os.action.<name>` capability;
- admitted machine actions are still marked `native-provider-must-revalidate`;
- firmware writes, Secure Boot/integrity disabling, consent bypass, audit erasure and untrusted execution are non-delegable in this policy layer;
- unknown actions are denied.

The trusted DAK native provider must independently authenticate the caller, validate handles/ranges, check current device and system state, enforce capabilities and perform the effect. Reaper policy cannot elevate itself.

## Test and verification

The Reaper fixture is `policy/tests/os_component_catalog_v1.rpr`. It checks the full count, all twenty domains, stable lookup IDs, platform tagging, exact-owner preferences, destructive-action confirmation, exact machine capabilities and service-state transitions.

Python test harness: `tests/test_os_component_catalog.py`. It invokes both Reaper execution engines and syntax-checks the source module and fixture. The DAK CI job initializes the pinned Reaper submodule and runs this test explicitly.

Run locally:

```sh
python -m unittest tests.test_os_component_catalog -v
```

A passing test proves the catalog and policy behavior on the Reaper reference runtime and VM. It does not prove that a kernel subsystem, driver, compositor, service manager, filesystem, network stack or device adapter is complete.

## Native implementation roadmap

1. Bind `ui.shell`, `ui.windowing` and `ui.controls` to the existing MORA host shell and the canonical DAK window/session contracts.
2. Bind `files.storage` to a trusted VFS/filesystem provider with explicit mount, ACL, quota and recovery contracts.
3. Bind `identity.accounts` and `security.privacy` to the capability manager, authentication and consent providers.
4. Bind `kernel.architecture`, `runtime.processes` and `hardware.devices` to the kernel, scheduler, service supervisor, device manager and driver ABI as each implementation becomes available.
5. Bind `network.connectivity`, `power.energy` and `display.graphics` to native platform providers and test against real hardware or qualified virtual devices.
6. Bind `applications.packages`, `developer.terminal`, `virtualization.compatibility` and `media.printing` to user-space services with explicit sandbox and host-interop boundaries.
7. Implement backup/recovery and accessibility through separately testable providers, with rollback, consent and assistive-technology evidence.

The inventory is intentionally cross-platform. DAK's native support matrix must be maintained independently and must not inherit an `implemented` claim from the source checklist.
