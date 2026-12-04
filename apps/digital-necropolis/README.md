# Digital Necropolis

**A Reaper-authored archive and recovery application for DAK.**

Digital Necropolis manages versioned capsules for approved system and user artifacts: machine snapshots, diagnostic evidence, offline creative assets, service state, execution traces and research records. It provides lifecycle policy, integrity-result admission, lineage, retention/legal hold, restore plans, bounded maintenance workers and responsive desktop/tablet/mobile view models.

## Architecture

- **Reaper backend:** `dak/system/digital_necropolis/`
- **Reaper presentation:** `policy/specs/ui/digital_necropolis.rpr`
- **System service policy:** `policy/specs/services/digital_necropolis.rpr`
- **NEXUS registration:** `policy/specs/nexus/services.rpr` and `catalogs/nexus-system-services.v1.json`
- **Capsule descriptor:** `schemas/dak.digital-necropolis-capsule.v1.schema.json`
- **Replica descriptor:** `schemas/dak.digital-necropolis-replica.v1.schema.json`
- **App manifest:** `manifest.v1.json`
- **Application schema:** `schemas/dak.digital-necropolis-app.v1.schema.json`
- **Responsive view-model schema:** `schemas/dak.digital-necropolis-view-model.v1.schema.json`
- **Typed native request schema:** `schemas/dak.digital-necropolis-host-request.v1.schema.json`

## UI surfaces

Desktop, tablet and mobile view models share one Reaper action/routing contract. The native DAK shell must render the returned view model and authenticate every action through the capability broker.

## Current maturity

The Reaper application, lifecycle policy, worker policy, source preflight, integrity scrub, journal audit, two-phase replica commit, NEXUS service registration and Reaper test fixtures are present in the integration branch. The trusted native archive storage provider, hashing/signature provider, authenticated IPC bridge, durable journal implementation and native shell renderer remain integration requirements. The app manifest records these boundaries explicitly.

Network replication is disabled by default. Reaper policy does not claim to compute hashes, commit durable writes, spawn isolated processes or render native widgets.

## Safety

- Read-only by default.
- Restore creates a new archive ID/generation and preserves parent lineage.
- Legal hold prevents automated expiry and deletion.
- Worker replicas are purpose-bound, least-privilege, quota-bounded and limited to 30 days.
- No root/execute/network/delegate capability is given to workers.
- Archived payloads are not executed, extracted or installed as part of indexing.
- The application is an artifact archive, not a consciousness-upload or biological-preservation system.

See [Digital Necropolis OS Application v1](../../docs/DIGITAL_NECROPOLIS_OS_V1.md) for the full contract, screen map, host adapters and verification gates.
