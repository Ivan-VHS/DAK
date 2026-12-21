# Changelog

All notable changes to DAK are documented here. Entries describe shipped, verifiable changes; proposals and roadmap items belong in issues or architecture records.

The format follows Keep a Changelog. Versions follow Semantic Versioning when a distributable release is versioned.

## [Unreleased]

- Added the local knowledge graph, project-specific learning paths, glossary and offline knowledge CLI; the repository-completeness workflow now validates these contracts.

### Added
- Added an explicit, retryable AUR rollback-recovery operation for interrupted boot-control recovery.
- Added regression coverage for unterminated architecture policies, corrupt recovery records, failed journal writes, and rollback retries.

### Changed
- Made AUR phase and boot-attempt mutations transactional in memory: failed durable writes restore the prior in-memory state.
- Required idempotent boot-slot restore and slot-confirmation callbacks across crash/retry boundaries.
- Hardened architecture-policy bounds checking and recovery-record validation.

### Fixed
- Prevented an uncommitted phase or boot-attempt value from being exposed after persistence failure.
- Allowed a persisted rollback-pending update to be retried without incrementing boot attempts again.
- Corrected the DABI64 desktop ABI test to use the canonical DAK_SYSTEM_DESKTOP_WINDOW_CREATE operation.

### Security
- Preserved fail-closed behavior for malformed update policies and invalid recovery records.
