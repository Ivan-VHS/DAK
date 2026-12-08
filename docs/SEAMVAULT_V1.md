# Seamvault v1.0.0 — system and product contract

## 1. Product definition

Seamvault treats personal decisions, promises and obligations as sealed contracts. A contract has a schema, identity, bounded weight, logical deadline, seal state, deterministic origin seed and explicit dependencies. Every attempt to fulfill a contract is adjudicated before a result is accepted. A fulfillment result is a record of evidence, not a promise or UI checkbox.

Seamvault is an application domain in DAK. Reaper is the language for portable domain contracts and conformance; the operating-system and shell integration belongs to DAK.

## 2. Domain invariants

| Invariant | Enforcement |
|---|---|
| Pact schema and identity are valid | Bounded schema validation before registration |
| Title contains 1–120 characters | Pact validator |
| Weight is an integer from 1 through 100 | Pact validator |
| Deadline is a positive logical tick | Pact validator |
| Only a sealed pact may be adjudicated | `adjudicate_pact` |
| A pact cannot be sealed twice | `seal_pact` |
| Fulfillment requires evidence | `fulfill_pact` requires non-empty evidence, maximum 4096 characters |
| A deadline breach voids the pact | Rejected when `current_tick > deadline_tick` |
| Each pact can be fulfilled at most once | Ledger result uniqueness |
| Result matches a sealed pact and its weight | Ledger admission |
| Dependency points only to an earlier sealed pact | Ordered insertion validation |
| Ledger collections are bounded | Pact/result/history limits: 10,000 / 10,000 / 50,000 |
| Same seed and ordered events yield the same report | Deterministic fold over insertion order |

### Pact record

`[schema, id, title, weight, deadline_tick, sealed, origin_seed, dependencies]`

### PactResult record

`[schema, pact_id, tick, weight, evidence, status]`

### Ledger record

`[schema, seed, tick, pacts, results, history]`

### Event record

`[schema, sequence, tick, event_kind, pact_id]`

The dependency rule is deliberately stricter than a generic arbitrary DAG API: each dependency must exist and be sealed before the dependent pact is registered. This makes the graph acyclic by construction and makes replay deterministic without a topological sort.

## 3. State transitions

```text
draft ──seal──> sealed ──adjudicate + evidence──> fulfilled
                   │
                   └── current_tick > deadline ──> void
```

A rejected operation returns an explicit error. It does not silently mutate the ledger. Logical ticks are manually advanced in the current Mora prototype; they are not wall-clock timers and do not imply scheduler functionality.

## 4. Architecture and dependency direction

```text
Mora desktop/mobile presentation
              │
              ▼
       DAK application adapter
              │
              ▼
      Reaper domain + ledger
              │
              ▼
      versioned .svl envelope
```

The Reaper core has no ambient filesystem, network or process effects. The browser panel stores only in the local browser profile and uses user-selected files for capsule import/export.

## 5. Desktop and mobile policies

- Desktop widths of 800 px and above select the wide three-column/sidebar policy; narrower windows select medium/two-column/drawer.
- Mobile widths up to 539 px select compact one-column/gesture-bar; wider layouts select expanded/two-column/button-bar.
- Both presentations use the same ledger and invariants.
- The current Mora panel reflows with CSS; the Reaper shell modules describe policy, not a native pixel renderer.

## 6. Capsule contract

A capsule contains:

- `schema: seamvault.capsule.v1`
- `version: 1.0.0`
- `build_code: SV-100-OMEGA`
- `seed`
- `ledger`
- `integrity: { algorithm: SHA-256, digest }`

The digest covers a canonical representation of the payload without the integrity field. The envelope is size-bounded to 16 MiB. A capsule with an unsupported schema, version, build code or mismatched digest is rejected.

**Integrity is not identity.** SHA-256 detects content modification relative to the digest supplied in the same file, but it does not prove who created the capsule. This release has no publisher signature, trusted-key registry, author authentication or anti-replay peer protocol. Import explicitly asks before replacing the current local ledger.

## 7. System integration status

| Layer | Status |
|---|---|
| Reaper pact/core/ledger contracts | Versioned source package; runtime conformance is CI-gated |
| Desktop/mobile presentation policies | Reaper source contracts |
| Mora browser user-space panel | Partial local implementation |
| Mora launcher, app registry and Commons catalogue | Registered |
| User-selected `.svl` import/export | Implemented in browser prototype |
| Native DAK storage/service provider | Not implemented; service ID is design-only |
| Durable WAL, crash recovery and native VFS provider | Not implemented by this application package |
| Authenticated multi-device synchronization | Not implemented |
| Scheduler, notifications and background reminders | Not implemented |
| Native C17 backend and binary | Not claimed |

The service design ID `dak.seamvault.v1` is reserved for a future provider contract. A provider must define durable transaction ordering, recovery behavior, VFS capability checks, event retention, conflict policy and authenticated capsule provenance before being marked implemented.

## 8. Release and conformance

Version: `1.0.0`  
Release code: `SV-100-OMEGA`  
Maturity: `partial`

The build script performs Reaper syntax checks, executes positive/negative conformance tests and executes the application fixture on both the tree-walk reference runtime and VM. It records source digests and output markers. The release script stamps the checked source package; it does not generate or sign personal user data.
