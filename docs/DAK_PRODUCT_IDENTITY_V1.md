# Duck product identity v1

**Canonical product name:** Duck  
**Canonical v1 technical product ID:** `DAK` (fixed-width compatibility token; never a display name)  
**Architecture:** x86-64 (Intel and AMD)  
**Desktop/session shell:** Mora  
**Boot identity contract:** `dak_product_identity_v1`

## Normative naming rule

The operating system is named **Duck** in every user-visible surface: boot menus, kernel banners, installer/live session, system settings, desktop/session labels, application catalogues, package and service descriptions, documentation, release names and support messages.

Do not use DAK, Dak or Dac as user-facing operating-system names. The existing `DAK` v1 product ID is retained only for binary/schema compatibility. A UI, boot banner or release label must render **Duck**, not the machine identifier.

Distinct product names are not OS aliases. Mora remains the desktop shell. DuckID remains the separately named identity broker/product and is not renamed by this OS identity correction. Limine remains the third-party bootloader. DuckBoot is the user-facing name for the Duck-owned boot/handoff component; existing `dakboot` implementation paths and protocol identifiers remain technical compatibility names until separately migrated.

## Canonical implementation contract

The freestanding kernel consumes the same C11 product identity record as host builds:

- `foundation/product_identity.h` defines the fixed-width v1 record.
- `foundation/product_identity.c` returns and validates the canonical v1 technical ID, `DAK`.
- The v1 record remains a compatibility identifier; it is not the user-facing product name.
- Display adapters must source the user-facing label **Duck** from their presentation contract rather than render the technical `product_id` field.
- CTest continues to reject unknown product IDs, unsupported versions, truncated structures and incorrect structure sizes.
- `boot/build-iso.sh` compiles the same C implementation into the freestanding kernel.

The record is only an identity label. It is not a hardware trust token, Secure Boot signature, publisher identity or capability grant.

## Naming migration map

| Existing surface | User-facing name / technical contract | Migration policy |
|---|---|---|
| OS labels, boot menus, kernel banners and system settings | **Duck** | Correct display copy immediately; never expose the v1 ID as a brand |
| v1 fixed-width product record | `DAK` | Preserve as a compatibility token until a separately versioned identity migration is tested |
| Mora desktop identity | **Mora · Duck** | Keep Mora as the shell name |
| DuckBoot product wording | **DuckBoot** | Correct user-facing wording; retain existing low-level boot/protocol identifiers |
| `duckos_*` C ABI symbols and `include/duckos` headers | Existing `dak_*` and `include/dak` compatibility direction | Versioned ABI migration; keep tested forwarding aliases until consumers move |
| `duckos_tools`, `duckos_services` import modules | Existing `dak_tools`, `dak_services` compatibility direction | Canonical entry points first; import shims remain during migration |
| `/etc/duckos`, `/var/lib/duckos`, `/run/duckos` | Existing `/etc/dak`, `/var/lib/dak`, `/run/dak` technical paths | Migrate transactionally; do not delete old state as an implicit side effect |
| Existing `DAK-*` build artifacts and checksums | Duck-branded release labels; existing filenames remain compatible until package migration | Change outputs, checksums, CI artifact paths and docs together |
| DuckID, Mora, Illidia and other distinct application names | Keep their canonical names | They are separate products/apps, not aliases for the OS |

## Compatibility and retirement rules

A global search-and-replace across C identifiers, ABI headers, boot handoff records, persistent paths and imported Python packages would silently break applications, tests and existing installations. The migration is therefore performed in reviewable layers:

1. User-visible labels and the booted kernel's product banner say **Duck**.
2. The existing v1 technical product ID remains `DAK`; do not silently change the record layout or ID.
3. New source-level APIs may add a distinct display-name accessor, but must not reinterpret the fixed-width v1 ID as display copy.
4. New public headers and internal namespaces may continue using the established `dak` technical spelling until a versioned ABI/path migration is approved.
5. Persistent state migration copies and verifies data before a new service is enabled; it never deletes old state as an implicit side effect.
6. A legacy identifier is removed only after repository-wide reference search, ABI/schema conformance, packaging migration, upgrade/rollback tests and a documented compatibility window.

No technical alias is allowed to appear as a user-visible product name. Compatibility code must be labelled as such and have an owner and retirement gate.

## Current release truth

Duck is still an experimental x86-64 operating-system foundation, not yet a complete daily-driver operating system. The identity correction does not promote the scheduler, process manager, VFS, filesystem, device drivers, networking, native compositor, installer, authenticated updater or recovery system to implemented status.
