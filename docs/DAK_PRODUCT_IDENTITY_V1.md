# Duck product identity v1

**Canonical user-facing product name:** Duck  
**Desktop/session shell:** Mora  
**Architecture:** x86-64 (Intel and AMD)  
**Legacy technical product ID:** `DAK` (compatibility identifier; not user-facing branding)  
**Boot identity contract:** `dak_product_identity_v1` (versioned technical contract)

## Normative naming rule

The operating system is named **Duck** in every user-visible surface: boot menus, kernel banners, installer/live session, system settings, desktop/session labels, application catalogues, package descriptions, documentation, release names and support messages.

Do not use DAK, Dak, Dak OS, DAK OS, DuckOS or other variations as the user-facing operating-system name. Use **Duck** exactly. The `DAK` repository slug and `dak_*` implementation identifiers are technical compatibility names only; they are not product branding.

**Mora** remains the desktop shell. DuckID remains the separately named identity broker/product. Limine remains the third-party bootloader. Existing boot/handoff identifiers may remain in code until a versioned migration is implemented and verified.

## Implementation boundary

The current repository contains a v1 C identity record and related tests. The existing technical ID `DAK` must not be globally replaced in C symbols, ABI headers, persistent paths or package identifiers as part of a visual/name-only update.

The user-facing display name must be represented separately from the legacy technical ID. The next compatible identity contract should expose both fields explicitly, for example:

- `product_id`: the stable technical identifier used by existing binaries and compatibility checks;
- `display_name`: the user-facing string `Duck`;
- `desktop_shell_name`: the user-facing shell name `Mora`.

Until that display-name field is implemented and consumed by the boot banner, installer, settings, desktop and release surfaces, the naming migration is **documented but not complete**. Do not claim those runtime surfaces already display Duck.

## Naming migration map

| Existing surface | User-facing name | Technical compatibility rule |
|---|---|---|
| Repository URL / repository slug | Duck in product copy | Keep the existing `DAK` repository slug |
| Boot menu and kernel banner | Duck | Keep `dak_product_identity_v1` until the display-name contract is versioned |
| Desktop/session | Mora · Duck | Keep internal `dak_*` APIs during migration |
| Installer, settings and app catalogue | Duck | Do not expose the technical ID as the product name |
| `dak_*` C ABI symbols and `include/dak` headers | Duck in visible labels only | Preserve ABI names until a versioned compatibility migration |
| `/etc/dak`, `/var/lib/dak`, `/run/dak` | Duck in user-facing documentation | Treat paths as implementation details; migrate only with transactional upgrade tests |
| DuckID, Mora, Illidia and other distinct applications | Keep their own names | They are not aliases for the operating system |

## Compatibility and retirement rules

A global search-and-replace across C identifiers, ABI headers, boot handoff records, persistent paths and imported Python packages could silently break applications, tests and existing installations. Apply changes in reviewable layers:

1. Introduce a versioned display-name field while preserving the legacy technical product ID.
2. Update boot menus, kernel banner, installer/live session and system settings to read the display name.
3. Update desktop shell labels, catalogues, release notes and documentation to use Duck.
4. Keep compatibility identifiers in code and storage paths until reference search, conformance tests, packaging migration, upgrade/rollback tests and a documented compatibility window pass.
5. Retire technical aliases only after all in-repository and external consumers have migrated.

No technical identifier should be presented as a user-facing product name. Compatibility code must be labelled as such and have an owner and retirement gate.

## Current release truth

Duck remains an experimental x86-64 operating-system foundation, not yet a complete daily-driver operating system. The naming contract does not promote the scheduler, process manager, VFS, filesystem, device drivers, networking, native compositor, installer, authenticated updater or recovery system to implemented status.
