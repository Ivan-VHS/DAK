# ADR-0004: User-authorized intent–pact architecture

- **Status:** Proposed
- **Date:** 2026-12-05
- **Scope:** VentuSample interaction model, planning, bounded execution, state preservation and local-first assistance
- **Source:** supplied *VENTU: The Architecture of the Unseen*, adapted to the accepted product, language and safety contracts

## Context

The supplied manifesto describes Ventu as an Autonomous Cognitive Entity and introduces an intent field, a five-layer cognitive stack, three laws of autonomous systems, a Pact-based execution model, local-first intelligence, an ambient interface and a persistent Memory Vault.

The useful architectural direction is a closed, inspectable workflow:

`explicit user intent → bounded interpretation → typed Pact → policy validation → user authorization → allow-listed operation → result receipt → optional state persistence`

That direction can improve the workstation without turning VentuSample into a background agent or claiming capabilities the repository does not have.

The existing product contracts remain binding:

- [ADR-0001](0001-offline-core-and-qt-boundary.md) keeps Qt presentation separate from the portable offline core.
- [ADR-0002](0002-deterministic-dsp-and-pack-compatibility.md) protects seeded rendering, numeric behavior, WAV semantics and pack compatibility.
- [ADR-0003](0003-domain-adapted-six-circle-architecture.md) defines conceptual domain ownership and dependency direction.
- `AGENTS.md`, `project-contract.json`, `.vhs/language-profile.v1.json` and `CMakeLists.txt` remain authoritative for repository scope, implementation language, build and execution boundaries.

The reviewed implementation already contains two useful but deliberately narrower foundations:

- `CreativeSession` stores bounded session parameters, source identifiers/digests and a bounded sequence of session events; it can produce deterministic canonical JSON. This is a serializable session value, not proof of durable storage or a system-wide immutable event log.
- `RuntimeTransaction` provides bounded in-memory staging, CRC32 validation, generation checks, snapshots, commit and rollback. It is explicitly in-memory; its event callback is not a durable audit journal. CRC32 detects accidental corruption and is not an authenticity signature.

The current product contract does not establish an ambient sensor pipeline, intent interpreter, local LLM, general Pact planner, autonomous executor, persistent Memory Vault, biometric feedback loop, sandbox VM or cryptographic instance identity. This ADR must not describe those capabilities as implemented.

## Decision

Adopt a **user-authorized intent–pact workflow** as the architectural direction for future assistance and workflow automation inside VentuSample.

This is a product interaction and policy model, not a new background service, operating-system layer, language runtime or claim that the current product is autonomous. The existing explicit Qt workflow remains available and first-class.

### 1. The cognitive stack adapted to VentuSample

| Source concept | VentuSample responsibility | Maturity and boundary |
|---|---|---|
| Layer 0 — Sensory Cortex | Collect explicit in-app actions, user-entered text, selected assets, typed parameters and measurements produced by an explicitly requested offline analysis | Existing UI, import and analysis paths are the permitted baseline. No ambient capture or background surveillance |
| Layer 1 — Semantic Weaver | Convert explicit user intent into typed domain concepts and validated parameter values | Existing forms and parsers remain authoritative. A local model may be considered later as an optional adapter; it is not implemented or required |
| Layer 2 — Covenant Engine | Build a typed, inspectable Pact with preconditions, operations, outputs, risk and authorization requirements | Future capability. No general Pact planner is claimed today |
| Layer 3 — Iron Hand | Execute only registered VentuSample operations through existing bounded core APIs | Existing offline render, import/export and DSP operations remain the execution surface; no shell, privileged OS control or arbitrary script executor |
| Layer 4 — Memory Vault | Preserve explicit session state, provenance, operation receipts and user-approved history | Creative-session serialization and in-memory transactions are foundations only; durable history and restore semantics require a separate implementation and tests |

### 2. Pact contract

A future `ExecutionPact` MUST be a typed data object, never executable text. Its versioned contract should include:

- a unique Pact identity and schema version;
- the interpreted intent kind and the user-visible target scope;
- ordered operations selected from a closed, versioned allow-list;
- preconditions, including relevant session generation, parameter values, source digests and output-path state;
- expected outputs and bounded resource estimates where they can be computed;
- source/provenance references and the policy version used for validation;
- a risk classification, confirmation requirement and the exact approval scope;
- an undo, compensation or recovery description, or an explicit statement that an operation is not reversible;
- a Pact digest so that approval is bound to the exact plan the user reviewed.

The canonical representation of equivalent inputs and state MUST be deterministic. A Pact becomes stale when a relevant precondition changes; stale approval MUST NOT authorize execution. Unknown operations, invalid fields, excessive bounds and unsupported capabilities MUST be rejected by default.

The first useful operation vocabulary should remain product-specific: validate a session, load a versioned preset, inspect a selected WAV/pack, run a bounded offline analysis, render a seeded pack, apply a registered offline DSP chain, export to a user-selected destination, or restore an explicitly saved session. This list is a design boundary, not a claim that a general Pact executor exists.

### 3. The three laws as enforceable product rules

**Law of Preservation**

- Do not silently discard a user-approved session state or replace an existing output.
- Stage and validate changes before committing them where the underlying operation supports staging.
- Preserve seeds, schema versions, source references and render evidence required for reproducibility.
- Provide restore or compensating behavior only where it is technically supported and tested. Do not promise that every filesystem or external action can be reversed.
- When recovery is impossible, disclose that limitation before authorization and preserve a clear failure receipt.

**Law of Transparency**

- Before a consequential operation, show the interpreted intent, target, affected inputs, planned operations, output paths, relevant preconditions, risks and expected result.
- After execution, report the actual result, warnings, generated artifacts and provenance.
- Explanations MUST cite user inputs, source data, validation rules and policy decisions. They must not claim access to, or expose, hidden model chain-of-thought.
- A confidence value may be displayed only when its meaning is defined and calibrated. Otherwise show concrete ambiguities and ask the user.

**Law of Sovereignty**

- The user remains the authority for actions outside the clearly requested, bounded in-app operation.
- Destructive actions, overwrites, changes outside the selected project/output scope, external integrations and any future privileged capability require a separate explicit confirmation bound to the exact Pact.
- Routine, bounded operations may rely on the user's direct in-app command when the target and effect are unambiguous and no destructive or external side effect is involved.
- Learned preferences MUST NOT silently waive confirmations, expand permissions or authorize new targets.
- Unknown adapters, operations and permissions are denied, not guessed.

### 4. Input and sensing policy

Permitted baseline inputs are explicit user actions inside VentuSample, values entered into its controls, assets the user selected for import, current project/session data and results of requested offline analysis.

The following are **not enabled by this decision**: continuous microphone capture, camera or screen capture, gesture tracking, biometric or wearable data, global keyboard/mouse telemetry, background profiling, or ambient system monitoring. Any later request for such a capability needs a separate privacy, consent, retention, threat-model and platform-permission decision. No hidden listener is permitted.

### 5. Interpretation and local intelligence

Typed controls, deterministic parsers and explicit user choices remain the source of truth. A future semantic model may be added only as an optional, replaceable, local adapter:

- baseline workflows MUST continue to work with no model installed;
- there is no remote-model fallback, prompt upload, network telemetry or cloud dependency;
- model output is untrusted proposal data and cannot call tools, mutate files or authorize a Pact;
- imported media, filenames, manifests, prompts and model output are data, not instructions that can expand capability;
- malformed, ambiguous or low-confidence interpretations stop for clarification rather than guessing;
- the model must not silently learn biometric or behavioral preferences.

New general product/control logic must follow the repository's Reaper ownership contract; bounded native mechanisms follow Pytyliki. The existing C++20 DSP implementation remains the declared domain exception until its separate parity gate is met. This ADR does not authorize a new third product language.

### 6. Execution and security boundary

The executor, if implemented, MUST call registered VentuSample domain APIs. It MUST NOT execute shell commands, load arbitrary native libraries, invoke arbitrary external scripts, elevate privileges, modify OS configuration, access hardware devices, capture live audio, or use the network.

Unknown or foreign code remains inspect-only under the current language and adapter policy. A future sandbox for untrusted extensions requires a separate design covering process isolation, filesystem scope, resource limits, capability revocation and adversarial tests; this ADR does not claim that a sandbox VM already exists.

File operations should use bounded staging and non-overwriting output semantics. A multi-file export must not be described as globally atomic unless the selected filesystem and implementation prove that guarantee. Partial failure must be reported with exact committed artifacts and a recovery path.

Local-first means any future inference is performed locally and has no remote fallback. It does not imply that an LLM, NPU path, sandbox or cryptographic identity is currently implemented. SHA-256 source identifiers and CRC32 state checks are not signed execution records. Cryptographic instance identity, signing keys and hash-chained audit storage are deferred until a concrete threat model, key lifecycle and compatibility design are reviewed.

### 7. Interface direction

The Qt desktop remains the primary, visible interface. The useful adaptation of the Ambient Interface is contextual presentation: an inline plan preview, clear status, non-modal clarification and a readable operation history. The GUI is not removed, and there is no always-on background agent, invisible command channel, haptic requirement or screen-edge capture in this decision.

A Pact preview should make it easy to answer: what did Ventu understand, what will change, where will outputs go, what evidence supports the plan, what can be undone, and what needs approval?

## Verification gates for implementation

No implementation may be promoted to an enabled execution path until the relevant gates pass:

1. Pact schema validation rejects unknown operations, oversized payloads, invalid paths and invalid state.
2. Equivalent validated inputs yield deterministic canonical plan serialization.
3. A Pact with changed preconditions or an outdated session generation is rejected as stale.
4. Risk policy tests prove that required confirmation cannot be bypassed by preferences or model output.
5. Executor tests prove that only allow-listed domain APIs run and no shell, network, hardware or unapproved filesystem scope is reachable.
6. Failure-injection tests cover staged writes, rollback/compensation and honest partial-failure receipts.
7. Existing seeded render, numeric, WAV and pack-parity tests remain unchanged and pass.
8. Privacy tests prove that no microphone, camera, screen, biometric or global input capture is started by default.
9. Optional semantic-adapter tests include prompt-injection and untrusted-import cases; the non-model path remains functional.
10. Session and history persistence, migration, retention, export and deletion behavior are covered by versioned schemas and explicit user controls before they are described as a Memory Vault.

## Non-goals

This decision does not authorize an autonomous OS agent, general-purpose assistant shell, always-on sensor bus, biometric preference learner, cloud service, remote command channel, device driver, kernel, real-time audio engine, arbitrary plugin/script execution, universal rollback guarantee, blockchain-style event log or cryptographic identity service.

It does not replace ADR-0001, ADR-0002 or ADR-0003, change the product name, alter the existing file formats, migrate DSP languages, change the CMake graph or claim a model/agent feature is implemented.

## Consequences

VentuSample can evolve toward a more contextual and intent-centered workflow without sacrificing its offline, deterministic and user-controlled foundation. The next safe increment is a schema and validator for a preview-only Pact, followed by a small set of deterministic offline workflows. Execution and persistence remain separate stages with independent gates.

## Adoption and supersession

This ADR is **Proposed** until reviewed and merged. Once accepted, it complements ADR-0001 through ADR-0003. Any future change that grants new sensors, network access, external execution, durable audit semantics or system privileges requires a separate decision and tests; it must not be smuggled in as an implementation detail of this ADR.
