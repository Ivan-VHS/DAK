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

## Native Mora System Intelligence surface — 2026-12-27

The native Qt Mora shell exposes the overview at **System Intelligence** (navigation index 4 and the home-screen shortcut). The surface is intentionally a truthful first vertical slice:

- It refreshes the host-session timestamp, host OS, host kernel version, architecture, logical CPU thread count, root-storage summary and host-side continuum-store availability.
- Every metric is labelled as host/session evidence. A host-side store is not presented as kernel telemetry.
- The system map distinguishes the running host desktop from the DAK boot, kernel/DABI64 and Service Yard components whose runtime providers are not connected.
- Failure forecasting is withheld until a native health/event stream supplies timestamped signals. The UI does not infer probabilities, confidence or severity from static labels.
- Update and recovery controls remain unavailable until a signed candidate, policy validation, inactive-slot staging and rollback provider are implemented and exposed through the native capability boundary.
- The improvement queue identifies these missing evidence dependencies. The existing System Control Center remains the repository/component navigator; it is not replaced by this operational overview.

This host-side surface is not a live DAK kernel monitor, native telemetry provider, predictive engine, updater or rollback implementation. Its refresh interval describes only how often the host snapshot is sampled by Mora. Kernel and service states remain unknown until supplied by a qualified native provider.

