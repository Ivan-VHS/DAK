# Duck product identity v2

**Canonical user-visible product name:** Duck  
**Desktop/session environment:** Mora  
**Architecture:** x86-64 (Intel and AMD)  
**Desktop/session shell:** Mora  
**Boot identity contract:** `dak_product_identity_v1`

## Normative naming rule

The operating system's visible name is **Duck** in boot menus, desktop and mobile shells, system settings, application catalogues, installers, user-facing package descriptions, documentation, release notes and support messages.

Use **Mora** for the desktop/session environment. Do not use the repository slug as the operating-system brand. Keep DuckID, Illidia and other distinct first-party product names separate; they are not aliases for the operating system.

## Compatibility boundary

The existing compact v1 identity record remains unchanged by this visual refresh:

The freestanding kernel consumes the same C11 product identity record as host builds:

- `foundation/product_identity.h` defines the fixed-width v1 record.
- `foundation/product_identity.c` returns the canonical DAK record and validates caller-supplied records.
- the active kernel entry validates the record before writing its product banner;
- CTest rejects legacy product IDs, unsupported versions, truncated structures and incorrect structure sizes;
- `boot/build-iso.sh` compiles the exact same C implementation into the freestanding kernel.

The record is only an identity label. It is not a hardware trust token, Secure Boot signature, publisher identity or capability grant.

## Naming migration map

- Display name: **Duck**.
- Desktop/session name: **Mora**.
- Visual identity: Obsidian / graphite / chalk with a restrained signal-yellow accent.
- Keep application, telemetry, filesystem, network and security status semantics distinct from the brand accent.
- Use opaque, readable work surfaces; reserve translucency for transient shell chrome.
- Preserve keyboard operation, clear focus indication, reduced-motion behavior and high-contrast support.

## Compatibility and retirement rules

Duck remains an experimental x86-64 operating-system foundation. A polished Mora host preview is not evidence of a complete kernel desktop session. Do not promote scheduler, process management, VFS, filesystem, device drivers, networking, compositor, installer, authenticated updater or recovery capabilities beyond their verified implementation status.
