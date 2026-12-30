# Duck product identity v1

**Canonical product name:** Duck  
**Stable v1 machine identifier:** `DAK` (fixed-width compatibility value; never a display name)  
**Architecture:** x86-64 (Intel and AMD)  
**Desktop/session shell:** Mora  
**Architecture:** x86-64 (Intel and AMD)  
**Legacy technical product ID:** `DAK` (compatibility identifier; not user-facing branding)  
**Boot identity contract:** `dak_product_identity_v1` (versioned technical contract)

## Normative naming rule

The operating system's only user-facing product name is **Duck**. Use that exact spelling in boot menus, kernel banners, installer and live-session labels, system settings, desktop/session labels, application catalogues, package descriptions, documentation, release names and support messages.

Do not display repository slugs, ABI identifiers or legacy machine values as product names. The operating system is called **Duck**, not a variant or expanded form of that name.

Distinct product names are not OS aliases. Mora remains the desktop shell. DuckID remains the separately named identity platform. Limine remains the third-party bootloader. DuckBoot is the Duck-owned boot / handoff component name; its existing source paths and protocol identifiers remain technical locators.

## Implementation and compatibility contract

The current v1 C identity record has a fixed four-byte `product_id[4]` field. It stores `DAK\0` as a stable machine-compatibility identifier; it does **not** contain a human-readable display-name field.

- `foundation/product_identity.h` defines the fixed-width v1 record and the stable `DAK` identifier.
- `foundation/product_identity.c` returns and validates that exact v1 record.
- `tests/test_product_identity.c` verifies the v1 value and its size/version guards.
- UEFI boot text must display **Duck**, not the internal v1 identifier or repository slug.
- The v1 field width and stored value remain unchanged. Do not expand the structure, change its layout or reinterpret the ID in place.

A future record that carries a display name must use a separately versioned contract, with producer/consumer updates, compatibility tests and a documented migration. Until then, visible surfaces render the canonical product name **Duck** independently of the internal v1 machine identifier.

The record is only a compatibility identity label. It is not a hardware trust token, Secure Boot signature, publisher identity or capability grant.

## Naming and migration map

| Existing surface | Canonical user-facing form | Migration policy |
|---|---|---|
| Visible operating-system labels | **Duck** | Correct visible labels immediately; use this exact name everywhere. |
| GitHub repository URL / repository slug | `Ivan-VHS/DAK` | Keep the existing repository locator; never show it as the OS product name. |
| Fixed-width `DAK_PRODUCT_ID` value | `DAK` | Keep as the internal v1 machine identifier until a separately versioned identity migration exists. |
| `dakboot`, `duckboot`, `dak_*`, `duckos_*` source names and ABI symbols | Preserve current technical identifiers | Do not rename paths, public symbols or protocols as a cosmetic change. |
| Legacy `duckos` paths / persisted records | Compatibility-only values | Keep tested read compatibility; migrate persistent state transactionally in a versioned change. |
| `DAKBOOT_*`, `DUCKOS_*` diagnostic event names | Existing trace identifiers | Treat as technical telemetry names, not product branding. |
| Mora, DuckID, Illidia and other distinct product names | Keep their registered names | They are separate products or components, not alternate names for Duck. |

## Compatibility and retirement rules

A global search-and-replace across C identifiers, ABI headers, boot handoff records, persistent paths and imported Python packages could silently break applications, tests and existing installations. The migration is therefore performed in reviewable layers:

1. User-visible labels use **Duck** immediately.
2. The v1 four-byte machine ID remains unchanged and is never rendered as display text.
3. Established source paths, public headers, service names, persisted values and protocol identifiers remain compatible until their owners design a versioned migration.
4. Persistent state migration copies and verifies data before a new service is enabled; it never deletes old state as an implicit side effect.
5. A legacy identifier is removed only after repository-wide reference search, ABI/schema conformance, packaging migration, upgrade/rollback tests and a documented compatibility window.

No technical identifier should be presented as a user-facing product name. Compatibility code must be labelled as such and have an owner and retirement gate.

## Current release truth

Duck is still an experimental x86-64 OS foundation, not yet a complete daily-driver operating system. The identity contract does not promote the scheduler, process manager, VFS, filesystem, device drivers, networking, native compositor, installer, authenticated updater or recovery system to implemented status.
