# Oplag — extension and package ecosystem release roadmap

Treat OPlague as the Oplag product: extension/module infrastructure and package management. Preserve its current Reaper/Pytyliki-only executable-code doctrine and established naming/API rules.

## Delivery sequence

1. **Baseline audit:** map manifest/schema, package format, resolver, registry, loader, extension API/ABI, signing/integrity, tests and current integrations.
2. **Contract first:** document stable manifest, versioning, lifecycle, capability and compatibility rules. Add schema fixtures and backward-compatibility tests before changing consumers.
3. **Package lifecycle:** make discover → validate → resolve → install → activate → update → disable → uninstall work end-to-end, with rollback and deterministic lock data.
4. **Dependency/security behavior:** test conflicts, cycles, unavailable versions, malformed archives, path traversal, tampered hashes, untrusted publishers and resource boundaries.
5. **Extension runtime:** verify real loading and host interaction, failure isolation, unload behavior where supported, and clear diagnostics. Avoid claiming a sandbox unless it is technically enforced.
6. **Registry and author workflow:** complete publish/metadata/version workflows, validation automation and contributor documentation; use an actual test registry before production.
7. **Consumer integration:** test Oplag against Reaper, Pytyliki, Cascade and Ventu contracts without coupling unrelated internals.
8. **Release readiness:** clean builds, API/ABI compatibility report, security/dependency audit, package fixtures, docs, checksums and release candidate.

## Definition of done

A third-party sample extension can be packaged, validated, installed, loaded, upgraded and removed using documented commands; failures leave the environment recoverable.