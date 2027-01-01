# DAK Product Naming Standard

## Canonical identity

The operating-system product name is **DAK**. The expanded product label is **DAK OS**.

Use this spelling and capitalization in public documentation, interfaces, desktop surfaces, installer screens, release notes, CI display names, manifests, support material and product artwork.

## Application

- Use **DAK** for the platform, kernel, desktop, host services and operating-system-owned components.
- Use **Mora** for the desktop shell and **DAKBridge** for the compatibility/launch boundary.
- Use DAK-prefixed names for new platform-owned paths, assets, workflow labels and identifiers.
- Update all producers, consumers, fixtures and tests together when changing a versioned wire format, ABI symbol or persistent identifier.
- Preserve unrelated product names and technical language terms; do not rewrite third-party names or structural-typing terminology as part of a brand migration.

## Release gate

A release or documentation update must not introduce the retired operating-system brand in any user-facing surface. Brand checks run in CI against the canonical README, architecture overview and Mora desktop pages.
