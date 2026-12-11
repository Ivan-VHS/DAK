# Unified Flow — DAK

The release graph now covers all nine repositories. Reaper is the sole target language for repository-owned executable behavior; see the Reaper-only source policy and each repository's pinned migration inventory. Existing integration contracts remain compatibility boundaries while source migration is in progress.

DAK coordinates the ecosystem release train and owns two user-facing components: Mora and Portal. It does not absorb peer source trees or load peer code into the kernel.

Mora is a declarative, host-side projection of approved backend state. Portal is a source-linked documentation and evidence index. Both remain components of DAK, not separate repositories.

Incoming changes are prepared as versioned migration-package receipts. Each target repository gets its own draft PR, native CI and review. Merges are sequential under branch protection; GitHub does not provide a transaction spanning several repositories.

See [the canonical graph](../federation/unified-flow.v1.json), [package schema](../schemas/migration-package.v1.schema.json) and [the validator](../tools/validate_migration_flow.py).
