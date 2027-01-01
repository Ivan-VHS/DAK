# Reaper Backend Binding v1 — VentuSample

**Binding:** `RPR-FED-005` · **Adapter:** `ventusample.audio`  
**Canonical contract:** [Reaper Backend Federation v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_BACKEND_FEDERATION_V1.md)  
**Machine-readable binding:** `.architecture/reaper-backend-binding.v1.json`

## Responsibility

VentuSample is an offline procedural audio workstation. Its backend owns DSP graphs, offline rendering, preset storage and audio-domain error semantics. Reaper owns shared request typing, effect/capability admission and cross-repository orchestration. Pytyliki may supply native kernels only through an independently verified native adapter.

## Processing boundary

`Reaper control plane → typed audio request → VentuSample domain validation → DSP graph / offline render → versioned output and diagnostics`

Control-plane commands and DSP sample processing are separate execution classes. The current repository scope does not claim a physical audio-device host or network streaming backend.

## Real-time safety contract

For any future real-time callback path:

- no filesystem or network I/O;
- no blocking locks, synchronous IPC or compiler/service calls;
- no unbounded allocation, queue growth or recursion;
- no dynamic plugin loading from untrusted metadata;
- no waiting for UI, preset storage or report generation;
- parameter updates arrive through bounded immutable snapshots or fixed-size messages;
- the callback has a documented sample/block budget and deterministic overload behavior.

Offline rendering may use bounded worker scheduling and storage adapters, but it must not reuse that permission inside a real-time callback.

## Data integrity and verification

Preset and project mutations use versioned local state, explicit commit points, generation conflict handling and rollback. The existing Reaper audio contract fixtures and C++ runtime/preset tests are the starting evidence. End-to-end render latency, process-wide memory budget and a complete plugin ABI remain separate maturity gates; they are not implied by a successful contract check.
