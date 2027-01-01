# Reaper Backend Binding v1 — Pytyliki

**Binding:** `RPR-FED-002` · **Adapter:** `pytyliki.native`  
**Canonical contract:** [Reaper Backend Federation v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_BACKEND_FEDERATION_V1.md)  
**Machine-readable binding:** `.architecture/reaper-backend-binding.v1.json`

## Responsibility

Pytyliki is the native-mechanism provider in the federation. It owns bounded C11 mechanisms and target-specific execution details; Reaper owns the domain-facing types, semantic validation, effects, capability admission and backend dispatch.

The integration boundary is the existing native interop route, not a second language runtime or a generic network server. C ABI and DABI64 are distinct contracts and must not be conflated: a call uses only the ABI declared by its adapter descriptor.

## Native adapter groups

| Group | Responsibility | Admission requirement |
|---|---|---|
| Memory | Bounded allocation, alignment, copy and lifetime operations | Explicit capacity, ownership and region lifetime |
| Numeric kernels | Exact or target-specific computation | Width, overflow, precision and target profile |
| Native interop | Reaper-facing C ABI bridge | Version, structure size, pointer validity and ownership |
| Target mechanisms | CPU/device-specific operations | Host-issued capability and verified target descriptor |
| Diagnostics | Native measurements and trace evidence | Units, provenance and bounded output |

## Safety and limits

Network access remains disabled. MMIO, DMA, interrupt registration, firmware writes and other privileged actions are not implicitly enabled by a Reaper request. A manifest can describe authority requirements but cannot issue authority. Native pointers never cross the boundary without explicit representation, bounds and lifetime rules.

The backend engineering profile currently marks individual controls at their own maturity levels. The existing Reaper native integration workflow provides evidence for the tested ABI path; it does not certify all target mechanisms, device access or process-wide resource ceilings.

## Completion gates

1. Validate every ABI request and response against a versioned descriptor, including size, alignment, ownership and failure mapping.
2. Add negative and boundary fixtures for malformed structures, overflow, stale generations, denied capabilities and unsupported targets.
3. Measure bounded queue and cancellation behavior before introducing concurrent native services.
4. Promote a capability to `implemented` only when its mechanism and focused tests exist in this repository.

Do not move application/domain policy into Pytyliki merely because a mechanism is implemented here. Reaper remains the canonical backend contract owner.
