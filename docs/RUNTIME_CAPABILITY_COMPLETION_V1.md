# Runtime Capability Completion (RCC) v1

**Status:** architecture and Reaper policy are specified; a fixed-template C11 generator, descriptor validator, and Mora user-space build/load path are now present in source. This is a first vertical slice, not the complete broker-backed, sandboxed, hardware-enabled RCC runtime.

## Purpose

Runtime Capability Completion lets Duck respond when a user activates a control whose behavior is already named in the interface but is missing, partial or not fully described in the installed implementation.

The click is treated as a **capability request**, not as permission to execute arbitrary generated code. Duck resolves the request against its contracts and live device/service catalogue. If the gap can be completed safely in user space, the system prepares a bounded candidate while the current session stays alive. The candidate is activated only after verification, explicit authority checks, user approval where required, and a reversible handover.

The OS kernel is never asked to rewrite itself to satisfy a desktop button.

## User-visible behavior

When a user presses a control:

1. If its implementation is complete, Duck executes the existing implementation.
2. If it is partial, Duck composes already installed services and supported options first.
3. If a user-space implementation is missing but the contract and dependencies are complete, Duck starts an RCC task and shows its state in Mora.
4. If the description is incomplete, Duck first synthesizes a typed contract from the button/action schema, existing service APIs, current settings, reference tests and the selected device's reported capabilities. It asks one focused clarification only when required evidence is still missing. Unsupported hardware or missing dependencies are reported explicitly.
5. A verified candidate is staged as a new module generation. The existing module remains active until the candidate passes its health check; failure restores the previous generation.

This is "on the fly" in the sense that the OS session does not need to reboot. It is not in-place mutation of a running instruction stream or replacement of privileged kernel code.

## Placement in the Duck system graph

~~~text
Mora control / application action
        │ ActionIntent(feature_id, target_id, generation)
        ▼
Action Router
        ▼
Runtime Capability Completion Orchestrator (user space)
        ├── Capability Broker + Capability Ledger
        ├── Contract / capability catalogue
        ├── Device Fabric + service capability discovery
        ├── Reaper policy: gap, admission and state-transition decisions
        ├── optional local generator / deterministic templates
        ├── isolated build + static checks + contract tests
        └── Module Registry → Service Yard → atomic generation switch
                                      └── health check / rollback
~~~

Ownership remains explicit:

- **Mora** sends the action intent and renders progress, permission, unavailable and rollback states. It does not generate or execute privileged code.
- **Runtime Capability Completion Orchestrator** owns the request ID, idempotency, bounded queue, task state and completion journal.
- **Reaper** owns deterministic policy decisions and composition rules. Reaper output is not a substitute for native enforcement.
- **Capability Broker / Ledger** authorize each service and resource operation. Generated modules cannot mint, widen or inherit capabilities.
- **Device Fabric** supplies a generation-pinned hardware descriptor and the controls a device actually advertises.
- **Service Yard / Module Registry** own user-space module staging, lifecycle, health checks and rollback.
- **Native C11 mechanisms** enforce the narrow memory, IPC, process and device boundaries after their live integration is verified.

The canonical contracts remain DABI64 and the registered Reaper system-operation catalogue. A capability name in a request is only a reference: it must exist in that catalogue and be granted to the requesting principal. The example names in the fixture are proposed audio capability identifiers, not a claim that the current broker already registers them.

## Completion pipeline

### 1. Capture a typed intent

The UI submits a stable `feature_id`, target object ID plus generation, contract version, required capability IDs and a bounded resource budget. It does not submit shell commands, arbitrary paths or an unstructured prompt as executable instructions.

Repeated clicks with the same request identity are idempotent. A request for a recycled device/window generation is rejected as stale.

### 2. Resolve and synthesize the contract

The resolver checks, in order:

- whether the capability is already implemented;
- whether existing modules can be composed without new code;
- whether required services and target hardware are present;
- whether every advertised operation is supported by the current device descriptor;
- whether the feature contract is complete and version-compatible.

An incomplete description is not an automatic dead end. RCC compares the evidence required by the feature contract with evidence already available from the UI action registration, versioned service API, current settings, reference tests and live device descriptor. When the required evidence is present, Reaper may synthesize the missing contract fields deterministically and bind them to the selected API/ABI version. When evidence is missing or contradictory, the task enters `awaiting-clarification`; Mora asks only for the missing decision instead of inventing behavior.

The code generator is invoked only after the synthesized or existing contract passes validation. A complete implementation is reused, and a missing dependency or unsupported device is blocked before code generation.

### 3. Prepare a candidate in isolation

For an eligible user-space gap, a deterministic template or optional local model may prepare a candidate against the versioned contract. Model output, device metadata and imported manifests are untrusted data. The generation environment receives only the minimum sanitized interface description; it receives no kernel memory, credentials, unrestricted filesystem access or ambient device authority.

The candidate is written to a temporary, quota-limited workspace. It cannot overwrite the active module or user settings. Build time, CPU, memory, output size and retries are bounded. Network access is off by default; lack of a model or network must not prevent already installed features from working.

### 4. Verify before activation

A candidate must pass all of the following:

- schema and contract validation;
- ABI and version compatibility;
- source/artifact provenance and digest checks;
- sandbox policy and static validation;
- focused unit, negative and boundary tests;
- simulated-device tests, followed by target-device checks where available;
- explicit capability authorization;
- a ready previous generation and rollback record;
- the configured resource budget.

Passing policy or mock tests does not prove physical hardware support. Hardware-specific operations must be confirmed by the bound device/driver path.

### 5. Stage, approve, activate and roll back

After checks pass, Duck presents the requested authority delta and the resulting behavior. A capability grant is never inferred from the button press. Once authorized, the candidate is loaded into a separate user-space generation and health-checked. Only then is the registry pointer switched atomically.

If loading, health checks or the target operation fails, Duck switches back to the prior generation, revokes candidate-scoped capabilities and records the reason. Rollback must not erase user data or silently rewrite settings.

## State machine

| State | Meaning |
|---|---|
| `requested` | A UI or application action created a typed request. |
| `resolving` | Existing implementation, dependencies, hardware and available contract evidence are checked. |\n| `contracting` | Missing contract details are synthesized from verified evidence and versioned interfaces. |\n| `awaiting-clarification` | Required evidence is missing or conflicting; Mora asks for the smallest unresolved decision. |
| `reused` | Existing implementation satisfies the request; terminal success without generation. |
| `generating` | A bounded user-space candidate is being prepared. |
| `building` | Candidate compilation/build runs in isolation. |
| `verifying` | ABI, provenance, sandbox, tests, permissions and rollback are checked. |
| `awaiting-approval` | The user must approve a new capability or activation. |
| `staging` | A new module generation is loaded beside the current one. |
| `active` | Health check passed and the new generation is selected. |
| `blocked` | A contract, dependency, hardware or verification gate failed. |
| `cancelled` | The user cancelled before activation. |
| `rolled-back` | Candidate activation failed or its authority was revoked; the previous generation is restored. |

Only declared transitions are legal. A task cannot jump from `requested` to `active`.

## Headphone example: Advanced settings

When the user presses **Advanced headphone settings**, Mora submits:

`settings.audio.headphones.advanced` + the selected endpoint ID/generation.

The audio service and Device Fabric must first report the endpoint's actual capabilities. The panel may expose equalizer bands, channel balance, spatial modes, microphone monitoring, sidetone or other options only when the selected device/driver advertises and implements them. The exact list is device-specific; the example fixture is illustrative, not a hardware compatibility claim.

If an advertised control has no complete user-space settings implementation, RCC may complete its panel/policy adapter using the existing audio ABI. The result remains limited to the selected endpoint generation and its granted capabilities. Unsupported hardware operations stay unavailable; they are never simulated as working. The current Mora slice is explicitly a profile-preference editor, not an endpoint capability UI: the six generated controls save desired preferences and name the provider capability required for future actuation. No audio endpoint is modified by this slice.

**Current hardware boundary:** `docs/AUDIO_SUBSYSTEM.md` describes the initial PCM registry and buffer contract. The repository currently documents no concrete HDA, AC'97 or USB Audio driver. Therefore this change cannot make advanced physical headphone controls work on a booted machine by itself. Driver discovery, supported-control reporting and a real audio service/driver path are prerequisites for hardware-backed controls.

## Privilege boundary

RCC v1 may prepare and activate only isolated **user-space modules**. It must never auto-generate, compile, load or replace:

- kernel code or syscall handlers;
- bootloader, firmware or early-boot code;
- kernel drivers, DMA implementations or interrupt handlers;
- DABI64 or other public ABI definitions;
- memory manager, scheduler, capability broker or security enforcement code.

Those changes use the normal reviewed source/build/sign/release path and, where necessary, a controlled reboot. A signed driver from a trusted release may later be installed through the ordinary driver package workflow, but it is not generated and hot-loaded by RCC.

## Data, safety and reliability rules

- Default deny; no wildcards, ambient authority or generated privilege escalation.
- Bind device/window handles to ID plus generation to defeat stale-object reuse.
- Never trust model output, device strings, manifests or generated source.
- Run candidate work outside the real-time audio callback and interrupt context.
- Never block the UI or audio stream while resolving/building; communicate progress asynchronously.
- Use bounded queues, quotas, deadlines, cancellation and finite retries.
- Store a local audit receipt with request ID, contract version, artifact digest, test results, granted capabilities, module generation and rollback outcome.
- Keep user configuration separate from generated code and preserve the prior working configuration.
- If completion is unavailable, retain ordinary settings and report a precise reason.

## Request contract

The machine-readable request is [runtime-capability-completion.v1.schema.json](../schemas/runtime-capability-completion.v1.schema.json). The reference instance is [runtime-capability-completion.request.v1.json](../tests/fixtures/runtime-capability-completion.request.v1.json).

The request schema deliberately fixes `target_layer` to `userland`. `contract_evidence` lists the verified source categories available to contract synthesis. Kernel/driver requests must go through the reviewed release process instead of this runtime path.

## Implementation map and maturity

| Slice | Deliverable | Status |
|---|---|---|
| P1 | Reaper policy for gap classification, admission and layer-specific activation rules | Implemented as a reference policy module and imported by Duck Core; Reaper smoke/CI evidence is pending |
| P2 | Native C11 bounded task store, generation-safe request IDs, audit receipt and broker-backed admission | Not implemented. The C11 generator and extension metadata validator are implemented, but they are not the full task store or broker integration |
| P3 | Isolated compiler/runner, provenance verifier, module registry, health check and atomic rollback | Partial: Mora starts a fixed compiler executable with an argument list, builds the reviewed generated template, loads the extension and validates its ABI/metadata. A sandbox, provenance/digest admission, registry generations, health checks and rollback are not implemented |
| P4 | Mora Action Router/progress UI and service IPC integration | Partial: the native audio panel exposes one RCC button, build status and dynamic profile controls. General Action Router, broker IPC and service lifecycle integration are not implemented |
| P5 | Audio endpoint capability discovery, real HDA/USB Audio driver support and hardware-backed headphone adapter | Not implemented. The current panel saves profile preferences only; it does not apply EQ, ANC, spatial audio, sidetone, output limits or sample-rate changes to a device |

The existing C11 Capability Broker is a host-tested authorization primitive, but the repository's [Capability Broker boundary](CAPABILITY_BROKER.md) states that syscall/IPC dispatch does not yet enforce it in the booted kernel. Likewise, the audio subsystem currently lacks concrete hardware drivers. RCC must not be marked runtime-integrated until these dependencies are wired and tested on the exact target.

## Acceptance criteria

1. A complete capability is reused without generating code.
2. A partial or missing user-space capability can create one bounded, idempotent request only when its contract, dependencies and target are valid.
3. An incomplete contract, stale target generation, missing dependency or unsupported hardware is rejected with a typed reason.
4. Device controls not present in the target's advertised control set cannot appear as available.
5. Kernel, driver, firmware and ABI generation is rejected by policy.
6. Candidate code cannot access privileged resources before an explicit capability grant.
7. Invalid ABI, provenance, sandbox, tests, resource budget or rollback state prevents activation.
8. The user can cancel before activation; approval is explicit and auditable.
9. Candidate activation is generation-based and reversible; a failed health check restores the last good generation.
10. UI and real-time audio paths remain responsive while work runs asynchronously.
11. A passing reference-policy test is not reported as proof of a live module loader, running generator, physical headphone support or booted-kernel enforcement.

## Native RCC implementation increment

The native runtime target lives in `native/runtime_capability/` and is linked into the root build and native Mora build. Its C11 core owns bounded task, device and module-generation tables with idempotent request IDs, compare-and-transition task state, inventory revision/generation checks, and fixed-capacity event-journal integration. State mutation fails closed when the audit journal is full. The journal is currently in-memory, not a durable crash-safe disk audit store.

The userland module ABI passes only a feature/generation context and bounded byte buffers. A Linux worker loads the C module in a separate process. The sandbox compiler uses bubblewrap, a cleared environment, read-only system/toolchain/SDK paths, a private network namespace and CPU/memory/time/output limits. It rejects unsafe workspace paths, symlinks and non-ELF output, and returns a source/artifact digest receipt. This backend is Linux-only and fails closed if bubblewrap/user namespaces are unavailable.

The deterministic generator accepts a strict capability manifest and emits a descriptor-only C11 module listing exactly the operations already provided by hardware inventory. It rejects unknown fields, wildcards, duplicate operations and privileged kernel/driver/firmware/ABI namespaces. Unknown runtime requests return blocked; no hardware side effects are generated. The build command returns `activation=not-requested`.

The user-space module supervisor binds a trusted receipt to module ID, feature ID, generation and artifact digest, performs a worker health check, atomically updates the current-session manifest, retains the previous generation while leases remain, and supports rollback. The production receipt verifier must connect to real cryptographic provenance, tests and Capability Broker/Ledger grants. Modules are not automatically reloaded after reboot.

Mora's System page now shows the generation-pinned inventory and an Advanced Headphone Settings action. Existing host providers contribute audio, gamepads, GPU telemetry, manageable driver devices, network interfaces, volumes, displays and CPU; Linux additionally gets read-only sysfs metadata for PCI, USB, input, DRM, sound, Bluetooth, block, power and hwmon. This is host inventory, not proof of native Duck kernel Device Fabric binding or control support.

The headphone action creates a native RCC task. Current audio inventory reports inspect/PCM but not `audio.endpoint.configure`; the request is blocked, and no equalizer, spatial, sidetone or ANC control is invented. Even when a future provider advertises a control, the current Mora adapter blocks activation until a live broker grant and trusted verifier are connected.

| Component | Status |
|---|---|
| C11 task manager, generation transitions and in-memory journal | Implemented in host/user-space source; CTest added |
| Device inventory revision and advertised-operation check | Implemented; host providers + Linux sysfs metadata only |
| Manifest-driven descriptor generator | Implemented; descriptor-only, not a general AI function generator |
| Linux isolated compiler and worker | Implemented as Linux backend source; requires bubblewrap; Windows backend absent |
| Module generation supervisor | Implemented as user-space source with receipt callback, health check, lease retention and rollback |
| Mora RCC page | Integrated in source; host inventory and task creation, not live kernel service |
| Live Capability Broker enforcement | Not yet wired to the kernel syscall/IPC path |
| Native Duck Device Fabric across all buses/OSes | Not implemented |
| Physical headphone effects (EQ/spatial/ANC) | Not implemented; needs real driver/service API |
| Persistent crash-safe RCC journal | Not implemented; current journal is bounded memory |

The root `native/runtime_capability` CMake target builds the C11 core, native tests and Linux worker. The Mora CMake project includes the same RCC core. The native heritage workflow builds/tests RCC targets. CI must still complete successfully before build integration can be claimed as verified.
