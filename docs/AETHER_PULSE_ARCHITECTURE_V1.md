# AETHER-PULSE v1 — privacy-preserving device performance coordination

**Product:** AETHER-PULSE  
**Requested release label:** `1.0.0-FINAL`  
**Contract:** `dak.aether-pulse.profile.v1`  
**Owner:** DAK  
**Status:** architecture and deterministic policy contract; native sensor adapters, desktop/mobile packages and release binaries are not implemented by this change  
**Targets:** Windows x86_64 desktop; Android arm64 mobile

## 1. Decision and product boundary

AETHER-PULSE is an opt-in, user-visible performance observer and policy recommender for a user's explicitly paired DAK desktop and mobile devices. It summarizes supported operating-system performance counters and can recommend a bounded profile for AETHER-PULSE-owned worker threads.

It is **not** a hidden daemon, kernel module, driver, ambient surveillance service, human-presence detector or cognitive-state classifier. The process does not attempt to identify whether a person is nearby, infer attention or intent, estimate distance from a screen, capture application context, or act as an always-on microphone/radio sensor.

The release label is retained as the requested product target, not as a claim that v1.0.0 binaries exist. This architecture change ships no executable desktop/mobile daemon and does not grant system privileges.

## 2. Explicitly excluded collection and inference

The v1 contract prohibits the following inputs and derived features:

- Wi-Fi CSI phase, subcarrier responses, packet fingerprints or passive RF sensing;
- microphone input, raw audio, acoustic spectra, Doppler reflection analysis or speech-related features;
- magnetometer, camera, location, UWB or other environmental signals for estimating a person's presence or proximity;
- cognitive presence, attention, identity, occupancy, behavior or intent scores;
- raw TSC/CNTVCT values as cross-device entropy or presence signals;
- clipboard, keystrokes, screen contents, active-window titles, app content or process command lines.

A future proposal cannot silently add one of these fields: it requires a separate user-facing purpose, threat/privacy review, exact platform permission analysis and a new versioned contract. Human presence and cognitive-state inference remain out of scope for this product.

## 3. Supported observation model

Collection is disabled by default and starts only after an explicit user action in the visible desktop/mobile client. The adapter reads only public, OS-supported, read-only performance sources that are available for that device and current permission state.

The v1 aggregate metrics are:

| Metric | Definition | Missing-value behavior |
|---|---|---|
| `cpu_pressure_permille` | OS-reported aggregate CPU utilization, normalized to 0–1000 | unavailable, never fabricated as zero |
| `memory_pressure_permille` | OS-reported memory pressure / memory availability class, normalized to 0–1000 | unavailable, never inferred from process names |
| `thermal_pressure_permille` | OS thermal-pressure state when a supported API exposes it; not a direct VRM/battery probe | unavailable when the platform does not expose a trusted value |
| `io_pressure_permille` | bounded aggregate I/O queue or throttling pressure reported by the OS | unavailable when unsupported |

The service MUST NOT require a 25 ms polling loop. The default sample period is 5 seconds, configurable from 1 to 60 seconds. The collector uses the lowest permitted cadence that satisfies the selected diagnostic mode and backs off while the device is idle or thermally constrained. There is no continuous high-frequency polling.

Each sample carries a monotonic sequence, a device-local monotonic timestamp and four aggregate pressure values; the schema version is carried by the enclosing JSON envelope. The wire/storage form is the strict JSON envelope in `schemas/aether-pulse.profile.v1.schema.json`. It contains no device serial, user ID, stable hardware fingerprint, process identity or wall-clock location.

### Deterministic aggregate

For four valid inputs in the closed interval [0, 1000]:

`pressure = floor((35*cpu + 25*memory + 30*thermal + 10*io + 50) / 100)`

The weights and rounding rule are part of algorithm version 1. Missing/invalid inputs produce `indeterminate`, not a fabricated score. The score is a resource-pressure estimate only; it does not describe a person or physical space.

Profile recommendation is deterministic:

- `power_save_recommended`: pressure >= 850 or thermal pressure >= 850;
- `responsive_user_requested`: the user explicitly requested responsiveness for this session and thermal pressure is below 700;
- `balanced_recommended`: otherwise;
- `indeterminate`: required metrics are unavailable or invalid.

A recommendation is not an OS command and does not silently change the system power plan, CPU frequency, network route, IRQ configuration, scheduler class or another application's priority.

### Bounded observation window

The pure Reaper policy now exposes a bounded window validator and read-only
summary in addition to the single-sample policy:

- `sample_fresh(sample, now_ms, max_age_ms)` rejects malformed, future-dated
  and over-age samples. Both time values are supplied by the caller; the
  policy does not read a clock.
- `window_valid(samples, now_ms, sample_interval_ms)` accepts only 1–300
  ordered samples, strict increasing sequence/timestamps, the configured
  1–60 second minimum cadence, and samples no older than the 300-second
  in-memory retention bound.
- `window_summary(...)` returns
  `[status, mean_pressure, peak_pressure, latest_recommendation, sample_count]`.
  An invalid window returns an explicit `indeterminate` result.

The window summary is diagnostic context only; it does not modify the v1
weighted-pressure formula, change the single-sample recommendation thresholds,
collect telemetry, or apply an operating-system setting. A future platform
adapter must still be visible, opt-in, read-only and separately verified.

## 4. Applying a profile

Default mode is `observe_only`. The only automatic adjustment permitted in v1 is lowering the priority of AETHER-PULSE's own non-critical worker thread when the user has enabled that behavior. A responsive profile requires an explicit session choice. Every other effect is a recommendation presented to the user.

Any future privileged adapter must separately enforce a narrowly scoped DAK capability and must reject operations outside the AETHER-PULSE-owned process group. A Reaper policy result is not authorization. The host adapter revalidates caller identity, capability generation, target process ownership, bounds and current user setting before making a change. It must support immediate rollback to the saved prior state.

## 5. Desktop and mobile execution model

### Windows desktop

- Run as a visible per-user desktop companion or a user-session worker launched by it.
- Use documented user-mode performance APIs and explicitly selected ETW providers where permission and provider availability allow.
- Windows service Session 0, kernel drivers, NDIS filter hooks, arbitrary kernel trace sessions and driver installation are not part of v1.
- Do not enumerate other applications' content or use process names/command lines as telemetry dimensions.
- A failed or denied provider returns an explicit `unavailable` state.

### Android mobile

- Run as a normal application. Continuous monitoring, when enabled by the user, uses an Android foreground service with a persistent, descriptive notification and the exact service type/permissions justified by the feature.
- Start the service from a visible app interaction and obey OS background-start, runtime-permission, power and lifecycle restrictions. The user can stop it from the notification and app settings.
- Use WorkManager/JobScheduler for deferrable periodic summaries; do not claim guaranteed continuous execution.
- Do not request microphone, camera, location, magnetometer, Wi-Fi scan/RTT or system-exempted privileges for performance telemetry. Do not call the package a system daemon or silently install it as a privileged system app.
- Unsupported hardware counters remain unavailable; no privileged NDK or vendor driver hook is assumed.

## 6. Cross-device coordination

Cross-device sync is off by default. Pairing and telemetry sharing are separate, explicit user choices on both endpoints. The mobile and desktop endpoints reuse the existing DAK Mesh Sync Protocol (RMSP v1) authenticated peer/session lifecycle and the existing Global Hive admission contract; AETHER-PULSE does not create another peer registry or a new UDP listener.

The sync capability is `aether.telemetry.sync`. Both endpoints must have:
1. a current authenticated RMSP peer identity and generation;
2. accepted local and remote telemetry-sharing consent;
3. a non-revoked capability grant for `aether.telemetry.sync`;
4. a fresh, established RMSP session;
5. an explicit user-selected active-device role for any handoff.

Do not send state-changing data in QUIC 0-RTT. Sync only coarse aggregate pressure values, metric availability, profile recommendations and protocol sequence metadata. Do not transmit raw sensor streams, process identities, app/context content or stable hardware IDs. Revoke pairing or either endpoint's consent and the sync stream stops; buffered telemetry is discarded according to the retention setting.

A handoff is user selected or confirmed in a visible UI. It is not inferred from RF, acoustics, device proximity, timer jitter or an ambient sensor. The two devices' monotonic clocks are independent and must not be compared as though TSC/CNTVCT counters shared a frequency or epoch. RMSP logical ordering and bounded round-trip/uncertainty metadata are sufficient for session sequencing; no entropy/coherence score is computed.

## 7. Data lifecycle and audit

- Collection default: disabled.
- Network default: disabled.
- Persistence default: disabled; a bounded in-memory ring buffer may retain at most 300 seconds while the session is active.
- Optional local history requires a separate user toggle, is limited to seven days in v1, and stores aggregates only.
- No cloud export, advertising ID, analytics SDK, third-party telemetry or remote control is included.
- Stop, permission revocation, process shutdown, failed authentication and capability revocation are terminal collection/sync events.
- Logs contain status/error codes and provider availability only; never raw metrics at high frequency, stable identifiers or application content.
- Export is a user-initiated action and emits a preview before writing.

## 8. Ownership across the Ivan-VHS ecosystem

| Repository | AETHER-PULSE role | Integration decision |
|---|---|---|
| `Ivan-VHS/DAK` | Product owner, user-facing lifecycle, capability/consent policy, desktop/mobile packaging and RMSP session integration | Own the canonical contract and platform adapter implementation |
| `Ivan-VHS/Reaper` | Language and compiler authority | No new language syntax or ambient sensor effect; DAK stores a pure policy module using the existing `craft` subset. Native runtime/system calls remain separate and capability-gated |
| `Ivan-VHS/Pytyliki` | Optional local numeric provider for explicitly started diagnostic measurements | May export bounded aggregate records through an explicit caller-owned API; no background polling or remote transport is added to Pytyliki |
| `Ivan-VHS/OPlague` | Read-only device inventory and source-capability evidence | May describe whether a documented provider is present; does not acquire continuous telemetry, install a driver or control a device |
| `Ivan-VHS/VentuSample` | Audio product | Not applicable; no microphone or ambient acoustic input |
| `Ivan-VHS/Kaskad` | Mathematical/research corpus | Not applicable; no person-presence or cognition model is introduced |
| `Ivan-VHS/Ynifed` | Separate utility | Not applicable; no runtime dependency |

No dependency is introduced from DAK back into the other repositories. Cross-repository integration consumes versioned contracts, not copied implementation.

## 9. Reaper policy boundary

`policy/specs/system/aether_pulse.rpr` is a pure policy layer. It validates normalized samples, computes a resource-pressure estimate, produces recommendations and checks dual-consent sync admission. It does not open hardware devices, access timers, create sockets, apply scheduler changes, read process memory or call a kernel provider.

The existing Reaper language contract remains authoritative. The module uses currently documented `craft`, `when`, `yield`, list and arithmetic forms only. It does not rely on the proposed `stream`, `flow`, `bind_kernel_counters` or `apply_os_power_plan` syntax.

## 10. Versioned contract and release gates

The JSON Schema and example profile are machine-readable architecture contracts. They intentionally describe a product that is disabled and not built. The label `1.0.0-FINAL` is not a binary release claim.

| Gate | Required evidence | State after this architecture change |
|---|---|---|
| A — deterministic policy | Reaper parser/VM tests; boundaries, missing metrics, dual-consent and scope-denial cases | Source/tests added; CI must run |
| B — desktop observer | user-mode adapter, permission and availability tests, no driver, no kernel hook, process ownership tests | Not implemented |
| C — Android observer | foreground notification, manifest/permission tests, background-start denial, stop/revoke behavior on supported devices | Not implemented |
| D — cross-device | RMSP authenticated session, bilateral consent, replay/0-RTT rejection, revocation and bounded payload tests | Contract only |
| E — release | pinned toolchains, reproducible Windows and Android builds, SBOM, signed artifacts, hash verification and release smoke tests | Not released |

Do not call the product `FINAL`, publish installers, tag a release or claim an always-on daemon until gates B–E have actual source, CI and platform evidence.

## 11. Verification and threat model

Required negative tests include: any prohibited signal field rejected; missing counters remain unavailable; collection defaults off; sync defaults off; consent on either endpoint missing; peer unauthenticated, stale or revoked; capability absent; session not established; 0-RTT state mutation; attempt to change another process or a global OS policy; invalid/overflowing metric; sample interval below 1 second; excessive ring-buffer retention.

A provider failure must degrade to an explicit unavailable value. It must never fall back to microphone, camera, passive RF, a kernel driver, raw hardware timers or an unverified vendor interface.

## 12. Platform references

- [Android foreground-service launch and background restrictions](https://developer.android.com/develop/background-work/services/fgs/launch)
- [Android 14 foreground-service types and permissions](https://developer.android.com/about/versions/14/changes/fgs-types-required)
- [Android Wi-Fi RTT requirements and permission model](https://developer.android.com/develop/connectivity/wifi/wifi-rtt)
- [Windows user-mode and kernel-mode boundary](https://learn.microsoft.com/en-us/windows-hardware/drivers/gettingstarted/user-mode-and-kernel-mode)
- [Event Tracing for Windows](https://learn.microsoft.com/en-us/windows/win32/etw/event-tracing-portal)
- [DAK RMSP v1](DAK_MESH_SYNC_PROTOCOL_V1.md) and [Global Hive peer admission](../policy/specs/network/global_hive.rpr)
