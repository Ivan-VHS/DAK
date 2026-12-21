# Ivan-VHS Portal

The Portal is the DAK-owned, static, source-linked overview of the Ivan-VHS repository federation.

## Ownership and authority

- The canonical topology, repository roles, components, contract edges, maturity labels, release stages and consistency policy live in [`federation/unified-flow.v1.json`](../federation/unified-flow.v1.json).
- Package shape and safety invariants live in [`schemas/migration-package.v1.schema.json`](../schemas/migration-package.v1.schema.json).
- Executable metadata validation lives in [`tools/validate_migration_flow.py`](../tools/validate_migration_flow.py).
- Per-repository implementation and CI outcomes remain in their source repositories. The Portal links to those sources; it does not replace them.
- Mora and Portal are DAK-owned components, not independent repositories.

## Publishing

The GitHub Pages workflow at [`.github/workflows/portal-pages.yml`](../.github/workflows/portal-pages.yml) uploads this directory as the Pages artifact. The source is static HTML and CSS: no browser runtime, third-party script, external font, source-code import or backend credential is required.

## Status semantics

The integration ledger on the landing page is a human-readable summary of the canonical graph. It is not a live CI dashboard and must not be interpreted as proof that a target's latest build is green. Use the repository Actions links for live run status.

When a contract changes, update the canonical graph first, then update the human-readable Portal summary in the same reviewed change. Keep these states distinct:

- **Documentation reference** — a source-linked evidence or research reference, not an executable dependency.
- **Specified only** — a contract exists but end-to-end interoperability has not been demonstrated.
- **Planned** — work is not yet implemented.
- **Implemented interoperability** — the declared interface is implemented; check the target's current CI for the latest validation result.
- **Partial** — only the explicitly documented part of the boundary is implemented.

Never invent metrics, infer health from documentation, or silently promote maturity because a PR exists.
