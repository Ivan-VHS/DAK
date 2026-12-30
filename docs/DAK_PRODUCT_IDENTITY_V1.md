# Duck product identity v2

**Canonical user-visible product name:** Duck  
**Desktop/session environment:** Mora  
**Architecture:** x86-64 (Intel and AMD)  
**Repository slug:** `DAK` (technical location only; not a product name)

## Normative naming rule

The operating system's visible name is **Duck** in boot menus, desktop and mobile shells, system settings, application catalogues, installers, user-facing package descriptions, documentation, release notes and support messages.

Use **Mora** for the desktop/session environment. Do not use the repository slug as the operating-system brand. Keep DuckID, Illidia and other distinct first-party product names separate; they are not aliases for the operating system.

## Compatibility boundary

The existing compact v1 identity record remains unchanged by this visual refresh:

- `foundation/product_identity.h` still defines `dak_product_identity_v1`;
- its fixed-width `product_id[4]` currently carries the legacy technical value `DAK`;
- `dak_product_identity_current()`, `DAK_PRODUCT_IDENTITY_VERSION` and `DAK_PRODUCT_ID` are ABI/source identifiers in this version, not approved display labels.

Do not rename C symbols, structure layouts, persistent paths, service imports or boot handoff identifiers with a blind replacement. Keep them as compatibility metadata until a separately reviewed, versioned identity migration updates the kernel, bootloader handoff, tests, packaging, upgrade path and rollback behavior together.

A renderer must not expose an internal compatibility ID as the product's display name. Where an early boot surface still renders the v1 ID directly, that surface remains a follow-up migration gate; this document does not claim the kernel banner or boot path has been migrated.

## Presentation contract

- Display name: **Duck**.
- Desktop/session name: **Mora**.
- Visual identity: Obsidian / graphite / chalk with a restrained signal-yellow accent.
- Keep application, telemetry, filesystem, network and security status semantics distinct from the brand accent.
- Use opaque, readable work surfaces; reserve translucency for transient shell chrome.
- Preserve keyboard operation, clear focus indication, reduced-motion behavior and high-contrast support.

## Release truth

Duck remains an experimental x86-64 operating-system foundation. A polished Mora host preview is not evidence of a complete kernel desktop session. Do not promote scheduler, process management, VFS, filesystem, device drivers, networking, compositor, installer, authenticated updater or recovery capabilities beyond their verified implementation status.
