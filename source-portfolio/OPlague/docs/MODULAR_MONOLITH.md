# Modular Monolith Architecture — OPlague

**Status:** Proposed integration baseline  
**Scope:** OPlague device inventory, driver intelligence and controlled hardware lifecycle  
**Relationship:** Complements `ARCHITECTURE.md`, `SECURITY.md` and the repository's project contracts.

## Target shape

OPlague is one cohesive device-lifecycle product with one authoritative domain model and one controlled workflow:

```text
Device Graph → Package Lens → Match Desk
             → Driver Plan → Authorization
             → Privilege Broker → Recovery / Verification
             → Change Receipt
```

The modular monolith is the product and policy boundary. It does **not** erase the security boundary between unprivileged inspection/planning and privileged host mutation. The privilege broker remains a small, separately constrained execution boundary when such operations are implemented.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Device Graph | Normalized device identities, topology and platform facts | Device changes |
| Package Lens | Bounded package parsing, metadata, hashes and signature evidence | Package execution |
| Match Desk | Exact hardware-ID matching, candidate ranking and reasons | Guessing compatibility |
| Driver Plan | Versioned, reviewable intended operations | Applying plans directly from UI |
| Policy / Authorization | User intent, admin consent and operation policy | Implicit privilege grants |
| Privilege Broker | Narrow allow-listed host operations and bounded parameters | General shell or arbitrary package execution |
| Recovery / Verification | Pre-change state, available restoration material and post-change evidence | Claims of guaranteed rollback |
| Change Receipt | Ordered authorization/action/result evidence | Fabricated success after timeouts |
| Workbench / CLI | Views and orchestration over shared domain services | A second lifecycle engine |

## Monolith rules

1. The shipped baseline remains read-only: discovery, bounded inspection, candidate matching and local evidence work without privilege.
2. Planning is pure with respect to the host. A valid package or signature never grants execution authority.
3. Privileged operations require an explicit user action, administrator authorization, compatible device match, integrity checks, policy approval and viable recovery behavior.
4. The broker accepts typed operations from a narrow allow-list. It has no general command runner and cannot be invoked by parsing or matching modules.
5. Timeouts and partial results remain unknown or pending until reconciled; they are never reported as a successful change.
6. CLI and desktop clients call the same planning and validation services. No client may maintain its own driver database or matching rules.
7. Build profiles may exclude privileged adapters, but all profiles share the same canonical schemas, domain logic and conformance tests.

## Migration gates

- **Inventory:** map discovery, package parsing, matching, plan records, broker calls, recovery artifacts and evidence receipts.
- **Canonicalize:** remove competing representations of device IDs, package metadata and operation plans only after consumers are identified.
- **Integrate:** route all workflows through one domain/application layer; keep the broker behind an explicit typed boundary.
- **Prove:** test malformed packages, ambiguous matches, denied authorization, replay, timeouts, partial application and recovery paths.
- **Release:** ship the read-only path independently of gated mutation features; publish exact operation support and evidence per release.

The architecture does not claim antivirus verdicts, universal driver compatibility or atomic hardware rollback unless separately implemented and evidenced.
