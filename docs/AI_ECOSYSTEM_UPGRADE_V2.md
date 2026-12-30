# Ivan-VHS AI Ecosystem — Upgrade Architecture v2

**Status:** architecture and delivery contract. It does not claim that planned model runtimes, weights, GPU backends or provider integrations are already deployed.

## 1. Audit baseline

The repository already contains meaningful foundations:

- `neural-system-contract.v1.json` and a 20-profile catalogue define the shared vocabulary. The current contract explicitly marks training and inference as disabled.
- `DAK/ai/neural_service.rpr` validates a bounded user-space request descriptor. It does not allocate memory, start a process, schedule work or execute inference.
- `agent/neuro_improve.py` is a real developer-side review proposal tool: source redaction, a native admission gate, bounded model output, patch validation and exact SHA-256 confirmation are present.
- `mora/apps/kontexa` provides deterministic text/cognition signals; it is not a trained language model.
- Kavun's vision search currently builds privacy-aware search plans and validates provider candidates; this is not image embedding inference.

The v2 work must preserve this distinction between contracts, implemented algorithms, verified model execution and production service.

## 2. Ownership map

| Repository | AI responsibility | Authority boundary |
|---|---|---|
| DAK | Canonical capability catalogue, user-space admission, local agent host, privacy and service lifecycle | Never run model inference in the kernel; model output cannot alter boot, firmware, drivers or kernel state |
| Reaper | Typed AI contracts, semantic orchestration, model/tool adapters, structured outputs and lifecycle semantics | Language/runtime semantics remain vendor-neutral; tools require explicit capability grants |
| SAM | Native C11 neural primitives, model validation, bounded training/inference and evaluation | No implicit network, persistence or telemetry; host owns model loading and process isolation |
| Pytyliki | Numeric kernels, deterministic evidence, calibration and hardware-capacity measurements | Numerical evidence is not an autonomous hardware-control decision |
| OPlague | Local device-risk and driver-evidence triage | Read-only recommendations; installation remains a separate privileged, human-approved workflow |
| VentuSample | Music/audio-specific inference, feature extraction, generation and offline enhancement | Neural workloads stay out of the real-time audio callback |
| DIND | Multimodal story/shot planning, video-model routing, temporal consistency and delivery QA | A plan is not a rendered video; publish only verified artifacts |
| Potreby | Adaptive fighting-game opponent policies and difficulty calibration | Adapt from observable match state; no hidden input, frame-perfect cheating or mutation of the simulation rules |
| Kaskad | Research assistance, formalization suggestions, counterexample discovery and evidence navigation | AI suggestions never become axioms, proofs or accepted mathematical claims automatically |
| Kungen | Source-grounded knowledge retrieval, synthesis and corpus maintenance | Every factual synthesis remains traceable to corpus evidence and revision history |

## 3. Shared inference contract

The first normative JSON Schemas are `schemas/ai-inference-request.v1.schema.json` and `schemas/ai-inference-result.v1.schema.json`. They define a bounded, provenance-bearing request/result envelope. Remote requests require an explicit approval flag and remote-inference capability; restricted data is local-only. Completed results require a passing validation outcome, while partial results remain explicitly partial.


Every model invocation must carry a versioned envelope with:

- stable `request_id`, `contract_id` and `contract_version`;
- project, task, purpose and declared data classification;
- model ID, immutable model version, artifact digest and runtime adapter;
- input schema, input digest, provenance and rights/license reference;
- explicit locality/remote-transfer decision and consent scope;
- deterministic seed where the task supports determinism;
- hard limits for input/output bytes, tokens/frames/samples, duration, memory, CPU/GPU time and concurrency;
- requested capabilities and allowed side effects;
- cancellation/deadline fields and a structured result status;
- provenance-bearing output, validation evidence and a stable diagnostic code.

Missing or unknown fields fail closed. A model name is not a model identity: pin version, digest, runtime compatibility and license.

## 4. Runtime and routing architecture

Use a local-first, adapter-based runtime:

1. **Policy admission** — validate purpose, consent, model license, payload class, resources and requested effects.
2. **Task router** — select a task-qualified model, not merely the largest available model.
3. **Execution adapter** — isolated CPU/GPU worker with cancellation, memory limits and bounded queues.
4. **Output validator** — enforce the task schema, content limits, evidence and domain-specific invariants.
5. **Human gate** — required for privileged actions, publication, irreversible writes, research-status promotion and safety-critical decisions.
6. **Audit receipt** — record model/version/digest, input/output digests, policy decision, resource usage and validation outcome without storing raw private payloads by default.

Cloud inference is opt-in per task. Never send hardware inventories, source code, user audio/video, credentials or private corpora merely because a provider is configured. Redact first, show the data boundary, then request explicit authorization. Redirects are prohibited for authenticated provider requests.

## 5. Agent architecture

Separate planner, tool executor and policy authority. The model may propose a plan; a deterministic host validates each action against an allowlist, scope, arguments, time budget and approval requirement. Tool output is untrusted data, not instructions. Every write is idempotent or guarded by a before/after receipt. No agent may grant itself a new capability.

Use bounded project memory with distinct session, task, project and user-approved durable scopes. Store summaries and provenance references, not indiscriminate conversation dumps. Provide deletion/retention policies and never use secrets as memory.

## 6. Evaluation system

Every shipped AI feature needs a task-specific golden set and regression gate:

- correctness and task success, including hard negative cases;
- schema validity, refusal correctness and policy bypass resistance;
- hallucination/evidence attribution for retrieval and research tasks;
- identity, temporal, audio, visual or numerical quality for media tasks;
- latency, peak memory, throughput, cancellation and degraded-mode behavior;
- reproducibility across pinned runtime/model versions;
- privacy leakage, prompt-injection and malicious-document tests;
- human review agreement and rollback criteria.

Track model changes separately from code changes. A model upgrade must not silently change a release's behavior.

## 7. Maturity vocabulary

Use only these labels in manifests and documentation:

- `planned`: design exists; no implementation claim.
- `contracted`: request/result contract and conformance cases exist.
- `implemented`: executable adapter or algorithm exists.
- `verified`: tests run against the claimed runtime and backend.
- `production`: deployment, observability, rollback, privacy and operational ownership are verified.

Do not use “AI-powered”, “neural”, “autonomous” or “GPU accelerated” as a maturity claim.

## 8. Delivery sequence

**A. Harden the current foundations.** Block provider redirects, add adversarial request/response tests, version shared contracts, verify path and artifact integrity, and make every repo report implemented versus planned capabilities.

**B. Establish interoperable runtime primitives.** Add a model registry, typed inference envelope, worker lifecycle, budget admission, cancellation, structured diagnostics and artifact provenance.

**C. Ship task-specific verticals.** SAM exposes a conformance-tested local CPU inference library; VentuSample adds an offline music worker; DIND connects real provider/renderer adapters; Potreby adds adaptive policies; Kaskad and Kungen add evidence-grounded research and retrieval tools.

**D. Evaluate and operate.** Create golden datasets, fixed regression suites, model release manifests, privacy review, resource telemetry and rollback.

## 9. Non-negotiable safety rules

- No inference or agent orchestration inside the DAK kernel.
- No model-generated command execution.
- No model-authorized driver/firmware/boot or privileged OS mutation.
- No model output is treated as proof, source citation, successful render or completed GitHub merge without independent evidence.
- Audio inference is offline-worker only unless a separate hard real-time design proves callback safety.
- No provider transfer without explicit per-task admission.
- Fail closed on stale, malformed, unsigned or incompatible model artifacts.

This document is the common architecture authority. Each repository owns its domain implementation and tests; DAK owns the cross-repository capability vocabulary and system-service boundary.