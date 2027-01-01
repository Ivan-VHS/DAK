# ADR-0002: Reaper combat boundary and deterministic update order

- Status: Proposed; product-canon reconciliation required
- Date: 2026-12-24
- Scope: Combat rules, host integration and simulation ownership

## Context

The repository contains two different combat directions: a tactical product-canon description and a Reaper real-time prototype with startup, active, recovery, hitstop, guard, CPU policy and a 60 Hz clock. The native C++ host is a separate legacy/tactical presentation proof and is not wired to the Reaper runtime. Treating both as completed authoritative engines would create two sources of truth.

## Decision

For the real-time Reaper path, combat rules live in Reaper modules. A host supplies normalized input packets and consumes immutable world snapshots; it does not duplicate damage, timing, guard, hitstop or round-resolution rules.

The update order is explicit and must remain stable: advance the fighters from their input packets, update facing, resolve contacts in the documented player order, then update round state. Any change to ordering is a gameplay change and requires regression coverage.

This ADR does **not** silently replace the tactical model in the product canon. Until that conflict is resolved in the product decision log, Reaper is the real-time technical prototype and integration target, not a claim that the full released product has switched to a real-time ruleset.

## Consequences

Positive:
- A presentation host cannot drift into a second combat implementation.
- The same input packet contract can be used by local control, CPU policy and replay.
- Combat changes can be tested without a renderer or operating-system services.

Cost:
- The native tactical host remains an interim path until it is connected to Reaper or replaced.
- The project must explicitly resolve the tactical-versus-real-time product decision.
- Reaper runtime availability is required to execute the .rpr acceptance suite.

## Implementation status

The 0.4.0 Reaper engine, CPU controller and public API exist. Reaper clock, replay, scene and acceptance source files are included in this update. Native host integration and product-canon reconciliation remain open. The acceptance programs are authored but not runtime-verified.
