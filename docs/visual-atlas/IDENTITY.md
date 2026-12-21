# DAK — Identity Profile

## Product truth
DAK is an **experimental x86_64 operating-system foundation** with separate kernel, native-contract, host desktop, browser-shell and mobile-PWA surfaces. The README explicitly warns that host and browser interfaces are not evidence of a complete kernel desktop session.

## Visual identity: Boot Deck
- **Metaphor:** a boot-and-hardware control deck: sharply bounded layers, exposed connectors and a clear separation between kernel execution and host-side experience.
- **Palette:** Carbon `#090A0B`; Chalk `#F2F0E8`; Boot Yellow `#FFD800`; Alloy `#7C7D76`; Slot Graphite `#30343B`.
- **Geometry:** hard rectangular plates, cut corners, bus traces, port markers and high-contrast boot-stage labels.
- **Typography:** heavy industrial grotesk for the DAK wordmark; monospaced system labels and addresses. No rounded consumer-app styling.
- **Graphic signature:** three stacked system plates with a yellow boot marker. The DAK name is used exactly; do not use alternate OS names.

## Verified product map
- **Kernel-side path described in the README:** Limine handoff → Boot Info validation → early frame allocation → bounded boot-audit journal → capability-ledger initialization. This remains experimental early boot.
- **Separate host-side surfaces:** Mora host desktop, browser shell and mobile PWA. They are not depicted as native kernel sessions.
- **Repository areas present:** `boot/`, `kernel/`, `runtime/`, `services/`, `native/`, `include/`, `desktop/`, `mobile-dak/`, `apps/`, `tools/`, `tests/`, `distribution/`, `packaging/`, `dakos/`.
- **Named utilities/surfaces:** `tools/build-live-image.sh` (live-image builder), `native/pkg/duckpkg.py` (package operations), `desktop/` and `mora/` (host-side presentation layers).
- **Workflow files present:** `.github/workflows/ci.yml`, `codeql.yml`, `dabi64.yml`, `boot-image.yml`, `native-polyglot-conformance.yml`.

## Accuracy boundaries
- Boot and kernel work is experimental; this atlas does not imply a complete process, syscall or graphical-session stack.
- The native Qt desktop package described by the README runs under the host operating system; it is not a DAK kernel session.
- Workflow presence is not a passing result. No boot-success rate, test count, coverage number or release readiness badge is invented.

## Asset isolation
The Carbon/Chalk/Boot Yellow palette, plate geometry and boot-deck visual language belong only to DAK. Do not reuse its system plates or wordmark treatment in other repositories.

## Evidence reviewed
`README.md`, `ARCHITECTURE.md`, `CONTROL_CENTER.md`, repository tree on `main`, and the listed workflow paths. Default branch: `main`.
