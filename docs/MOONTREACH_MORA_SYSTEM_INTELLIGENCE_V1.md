# MoonTreach in Mora — System Intelligence Center v1

## Overview

The DAK desktop exposes MoonTreach as a first-class Mora application named System Intelligence Center. It is opened from the Mora sidebar, the home-screen action and the command palette.

The screen has six views:

- Overview: system posture, source timestamp, architecture map and delivery snapshot.
- OS map: 13 components and their declared dependency edges.
- Failure forecast: risk severity, horizon, confidence, probability (only when supplied), observed signals and source time.
- Improvements: prioritised queue, selected tests and blockers from MoonTreach.
- Updates: channel selection, signed candidate evidence, inactive-slot staging, activation preparation and rollback request.
- Ecosystem / System Fabric: the eight pinned source workbenches, their ownership, runtime boundaries and intended integration routes.

## Data truth

The UI never invents a live system state. If the native host endpoint is unavailable, every component is shown as unknown and the dashboard labels the host disconnected. Browser CPU/memory values are not substituted for kernel telemetry. No risk probability is manufactured from a static score.

The visual graph uses the checked-in MoonTreach component ownership/dependency model. Runtime component states, risk forecasts, improvement items and update candidate data must arrive from the native host snapshot.

## Host API contract

The UI reads same-origin GET /api/moontreach/v1/overview with cache disabled. The response must conform to schemas/moontreach-control-center.v1.schema.json and identify source.runtime = native-host.

The snapshot must include:
- an ISO-8601 observation timestamp;
- source connection state and explicit capability list;
- states for known components only;
- forecasts with severity, observed signals, confidence and time horizon;
- improvement queue entries with priority, selected tests and blockers;
- update channel, staged/rollback state and signed artifact evidence.

The UI refreshes every 30 seconds while open. The native provider owns the timestamp and evidence; the UI does not turn a stale response into a current signal.

## Mutating endpoints

Every operation is separately capability-gated and requires a fresh user confirmation.

| Method and path | Required capability | Purpose |
|---|---|---|
| POST updates/channel | updates.select_channel | Set the preferred channel only |
| POST updates/stage | updates.stage | Re-verify candidate and write the inactive slot |
| POST updates/activate | updates.activate | Prepare a boot-slot switch; never reboot automatically |
| POST updates/rollback | updates.rollback | Request a guarded rollback to last-known-good |

The POST endpoints accept JSON and return a JSON result with an explanatory message. The UI sends X-DAK-User-Action: confirmed after the user approves the confirmation prompt. The host must still validate authorization, current source SHA, signatures, provenance, slot identity, policy and safe state independently. The browser is not a security boundary.

The activation endpoint MUST NOT reboot the machine. It may return activation_pending_user_reboot, after which Mora presents the status and the user decides when to reboot through the native system controls.

## Maturity boundary

This change implements the Mora presentation, the same-origin read-only collector, contract validation and capability-gated action client. It does not implement the privileged native DAK Host provider, kernel telemetry sources, predictive models, A/B slot writer or rollback driver. Until that host provider is installed and advertises the relevant capabilities, the dashboard remains visibly disconnected and all update actions stay disabled.


## System Fabric

The sixth **Экосистема** view joins `desktop/federation-catalog.v1.json` to the authoritative `federation/repositories.v4.json` source registry. The new view is documented in [DAK System Fabric v1](DAK_SYSTEM_FABRIC_V1.md). It presents the eight imported workbenches without implying that their source presence proves a native service or active runtime connection. All modules remain explicit-user-action only; automatic execution is disabled.
