# Duck product identity v1

**Canonical product name:** Duck  
**Stable technical product ID:** `DAK`  
**Architecture:** x86-64 (Intel and AMD)  
**Desktop/session shell:** Mora  
**Boot identity contract:** `dak_product_identity_v1`

## Normative naming rule

The operating system is named **Duck** in every user-visible surface: boot menus, kernel banners, installer/live session, system settings, desktop/session labels, application catalogues, package and service descriptions, documentation, release names and support messages.

The only user-facing operating-system name is **Duck**. Do not use DAK, Dak, Dac, DAK OS, Dak OS, DuckOS or Duck OS as alternate product names. The stable technical ID remains DAK.

Distinct product names are not OS aliases. Mora remains the desktop shell. DuckID remains the separately named identity broker/product and is not renamed by this OS identity change. Limine remains the third-party bootloader. DAKBoot is the DAK-owned boot/handoff component name going forward.

## Stable technical identity contract

The freestanding kernel consumes the same C11 product identity record as host builds:

- `foundation/product_identity.h` defines the fixed-width v1 record.
- `foundation/product_identity.c` returns the canonical DAK record and validates caller-supplied records.
- the active kernel entry validates the record before writing its product banner;
- CTest rejects legacy product IDs, unsupported versions, truncated structures and incorrect structure sizes;
- `boot/build-iso.sh` compiles the exact same C implementation into the freestanding kernel.

The record is only an identity label. It is not a hardware trust token, Secure Boot signature, publisher identity or capability grant.

## Naming migration map

| Existing surface | Canonical Duck surface | Migration policy |
|---|---|---|
| Legacy user-visible OS labels | Duck | Rename immediately |
| DuckBoot product wording | DAKBoot | Rename wording; retain vendor/protocol names |
| Mora desktop identity | Mora · Duck | Keep Mora as the shell name |
| `duckos_*` C ABI symbols and `include/duckos` headers | `dak_*` and `include/dak` | Versioned ABI migration; keep tested forwarding aliases until all consumers move |
| `duckos_tools`, `duckos_services` import modules | `dak_tools`, `dak_services` | Canonical entry points first; import shims remain during migration |
| `/etc/duckos`, `/var/lib/duckos`, `/run/duckos` | `/etc/dak`, `/var/lib/dak`, `/run/dak` | Installer creates canonical paths and migrates old configuration transactionally |
| boot artifact names containing `dakos` or legacy `Dak-` | `DAK-*` | Change build outputs, checksums, CI artifact paths and docs together |
| `duckboot` implementation paths/protocol records | `dakboot` | Rename with a versioned handoff and retained boot compatibility tests |
| DuckID, Mora, Illidia and other distinct application names | Keep | Not aliases for the OS product |

## Compatibility and retirement rules

A global search-and-replace across C identifiers, ABI headers, boot handoff records, persistent paths and imported Python packages would silently break applications, tests and existing installations. The migration is therefore performed in reviewable layers:

1. User-visible labels and the booted kernel's product identity use Duck; stable machine identifiers remain unchanged.
2. New scripts, service units and package commands use DAK; old commands are compatibility aliases, not product branding.
3. New public headers use `dak/`; old `duckos/` headers forward to them until all in-repository and external consumers have moved.
4. Persistent state migration copies and verifies data into DAK paths before a new service is enabled; it never deletes the old state as an implicit side effect.
5. A legacy identifier is removed only after repository-wide reference search, ABI/schema conformance, packaging migration, upgrade/rollback tests and a documented compatibility window.

No technical alias is allowed to appear as a user-visible product name. Compatibility code must be labelled as such and have an owner and retirement gate.

## Current release truth

Duck is still an experimental x86-64 OS foundation, not yet a complete daily-driver operating system. The identity contract does not promote the scheduler, process manager, VFS, filesystem, device drivers, networking, native compositor, installer, authenticated updater or recovery system to implemented status.
