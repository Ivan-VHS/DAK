# NervaFind integration profile — DAK

**Profile version:** 1  
**Integration state:** host-integration boundary documented; no application-catalog entry yet  
**Product boundary:** NervaFind must run independently on Windows before any optional DAK host integration is enabled.

## Purpose

Provide a low-friction way to find DAK source, native desktop components, contracts, documentation and selected build evidence. A future DAK desktop catalog entry may expose the standalone NervaFind executable, but only after the executable is released and its location is verified.

## Recommended index scope

- `desktop-native/src/` and `desktop-native/tests/` — native host application and tests.
- `apps/` — application-specific source and manifests.
- `include/`, `src/`, `contracts/`, `schemas/` and `services/` — interfaces and implementation contracts.
- `docs/` and `integrations/` — product, platform and ecosystem contracts.
- User-selected folders containing DAK logs or structured JSON reports.

Avoid selecting broad system roots. Exclude `.git/`, build/output directories, caches, generated artifacts, VM images, disk images, firmware binaries and other large or executable payloads from content extraction.

## Useful queries

```text
name:application_catalog
ext:cpp content:"ApplicationCatalog::load"
path:"desktop-native" content:"launchable"
ext:json content:"schema_version"
path:"docs" content:"host-native"
```

## Optional desktop hand-off

A DAK catalog entry for NervaFind is deliberately deferred until a signed or otherwise verifiable portable release exists. At that point:

1. Resolve the executable from an explicit user-selected or documented application location; never assume that `NervaFind.exe` is installed.
2. Keep the catalog item non-launchable when the executable is missing or its path cannot be validated.
3. Pass only documented command-line arguments; do not add implicit directory scans or background indexing.
4. Do not require a kernel, system service, administrator privilege, network connection or NervaFind runtime library.
5. Keep NervaFind useful when DAK is absent, stopped or unavailable.

## Safety and privacy

NervaFind indexes selected files and never modifies DAK source files. Opening executable results requires the explicit confirmation required by NervaFind's security model. A local index is not a security verdict and must not be used to infer that a binary is trusted.
