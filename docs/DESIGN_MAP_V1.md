# Duck / DAK — Design map v1

**Scope:** OS identity, kernel/host architecture documentation, native host desktop, browser reference preview and release evidence.  
**Primary journey:** Choose the documented platform and firmware target → Inspect the boot and kernel evidence → Review capability and policy boundaries → Open the host-native desktop surface → Inspect services and app catalogue scope → Verify the build, tests and release bundle.

## Information architecture

Platform → Boot → Kernel foundations → Capabilities and policy → Duck desktop / Mora → Services → Applications → Release lab → Documentation.

## Primary user journey

1. Choose the documented platform and firmware target
2. Inspect the boot and kernel evidence
3. Review capability and policy boundaries
4. Open the host-native desktop surface
5. Inspect services and app catalogue scope
6. Verify the build, tests and release bundle

## Surface map

### Boot and platform (boot)

Show firmware handoff, platform profile and boot evidence

- boot target and firmware mode
- stage/event log
- handoff validation status
- QEMU or hardware evidence

### Kernel foundations (kernel)

Describe the implemented kernel slice and its current limits

- boot stage
- memory/frame foundations
- exception/interrupt foundations
- pending subsystem boundary

### Capability and policy centre (capabilities)

Expose grants, quotas, delegation and revocation without conflating policy with enforcement

- capability ledger
- grant and generation
- quota/reservation state
- policy contract vs native enforcement label

### Duck desktop and Mora (desktop)

Present the host-native desktop separately from kernel boot

- host-managed windows
- app catalogue
- workspace/session policy
- browser preview disclosure

### System services (services)

Map host services and future kernel service boundaries

- service catalogue
- hardware adapters
- provider and host boundary
- implementation status

### Release and evidence lab (release)

Collect build, test, package and source-federation evidence

- source revisions
- build/test matrix
- release bundle
- known limitations

![Duck design map](../assets/identity/design-map.svg)

## Component and state model

system-shell · boot-target-card · boot-event-row · layer-boundary · capability-record · quota-meter · service-card · host-window · app-catalogue-item · evidence-link · release-matrix · status-banner.

State vocabulary: not-built · build-ready · boot-pending · boot-verified · platform-unsupported · kernel-subsystem-pending · policy-reference-only · host-service-available · desktop-host-running · release-validated · evidence-incomplete.

Every capability names its owner: firmware, kernel, reference policy, host-native service, desktop shell or browser preview. “Policy reference only” is not styled as an available kernel feature. Build/boot evidence always identifies the platform and firmware mode.

## Architecture and layer boundaries

| Layer | Public surface | Required distinction |
|---|---|---|
| Firmware / boot | Boot target and boot log | exact firmware and target evidence |
| Kernel | Kernel foundations | implemented slice vs pending mechanisms |
| Policy | Capability and desktop contracts | reference policy vs native enforcement |
| Host | Qt desktop and host services | runs under host OS; not kernel-owned windows |
| Browser | Mora/desktop preview | illustrative reference; not native compositor |
| Release | Build and test matrix | host binary vs kernel artifact |

## Layout and responsive behaviour

- **Desktop:** system navigator, layer-aware overview, main work area and persistent implementation-state rail.
- **Tablet:** collapsible navigation; kernel and host are separate sections/tabs.
- **Compact:** one architectural layer per screen; keep platform, owner and status visible.
- Never use the same icon or status badge for “specified”, “implemented in host” and “kernel enforced”.

## Interaction, evidence and accessibility

Each capability panel links to the relevant contract or build/test evidence. Host-only controls state that they run in the host environment. Use 4.5:1 normal-text contrast, 3:1 large-text/focus contrast, visible 2 px focus, 44 px targets where possible, keyboard access and reduced-motion handling. Status always includes text and a shape/icon.

## Design-system implementation map

| Layer | Contract | Adoption rule |
|---|---|---|
| Brand | Duck mark; DAK repository naming rule | product surfaces say Duck; engineering references say DAK |
| Tokens | dark/light system palette | map into Mora and native host controls |
| Architecture | firmware → kernel → policy → host | preserve trust boundaries in every diagram |
| Desktop | host-native window/app shell | do not imply kernel compositor |
| Capability | generation-bound grants and policy states | show policy vs enforcement boundary |
| Evidence | build/test/source matrix | bind claims to exact platform and scope |

## Verification gates

Run python tools/validate_identity_map.py. Check both themes, keyboard navigation, 200% text scaling, reduced motion and contrast. Audit one architecture diagram and one desktop screen to ensure kernel, policy, host and browser boundaries are not collapsed. Confirm no new kernel or OS completeness claims were introduced.