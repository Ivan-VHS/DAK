# Beelzebub AV — unified Duck security workbench

## Kernel policy-core integration (preview)

The Stage 1 freestanding kernel now links the BAV IPv4 firewall policy/control objects and Capability Ledger implementation, then initializes the boot-owned policy table during early boot. BAV CI builds that kernel image and runs the native firewall regression. This is kernel-resident policy infrastructure, not yet system-wide packet filtering: the NIC RX/TX path, TCP/IPv6, BAV IPC broker and process-owned handles are not connected. File open/execute interception and on-access antivirus are also not implemented. The current release must therefore remain a clearly labelled preview; see [BAV Kernel Integration v1](BAV_KERNEL_INTEGRATION_V1.md).

## Product shape

BAV is the single endpoint-security workbench for Duck OS. It brings the endpoint scanner, specialist security tools, policy contracts and telemetry into one application while keeping their verdicts separate.

The application has one shared functional shell with three selectable visual themes:

- **Brutalist Core** — black, white and Duck yellow; dense security-console layout.
- **Neon Glass** — midnight blue, cyan and violet; glass-style controls.
- **Nature Tech** — forest green, cream and gold; softer dashboard treatment.

Changing the theme changes presentation only. All themes use the same scanner, quarantine, reports and navigation.

## Core and application

- `apps/beelzebub-av/` — Java 21 Swing desktop workbench, CLI entry point, scanner, quarantine UI and tests.
- `security/beelzebub-av-source.parts/` — checksum-pinned advanced Java engine source bundle, reconstructed before compilation.
- `foundation/security.c` / `foundation/security.h` — C11 authorization contract and native regression coverage.
- `security/bav/components.v1.json` — versioned inventory of related security components and the limits of each integration.
- `.github/workflows/beelzebub-av.yml` — component-level regression jobs.
- `.github/workflows/bav-windows-package.yml` — Windows x64 app-image packaging workflow.

## Endpoint scanning capabilities

The Java user-space scanner currently includes:

- streaming SHA-256 and EICAR test-pattern detection;
- bounded local SHA-256 and exact byte-pattern feeds;
- an Aho–Corasick byte matcher that preserves matches across read-buffer boundaries;
- bounded ZIP entry inspection with file/entry/expansion limits and incomplete-coverage reporting;
- bounded script heuristics;
- bounded PE/COFF header and section-table validation;
- executable-section entropy and packer-section signals for manual review;
- selected-directory event monitoring;
- encrypted advanced-engine quarantine with digest verification and guarded restore;
- multi-engine orchestration with fail-closed/indeterminate outcomes when required engines or signed intelligence are unavailable.

A heuristic finding is not a proof of malware. In particular, PE entropy and packer-section signals require operator review.

## Related security components

The suite keeps different kinds of evidence separate:

- **Beelzebul**: the 66-rule read-only repository/source assurance tool. Its repository findings are not endpoint malware verdicts.
- **Veelsevul / AppGuard**: application policy and C11 guardrails with selected wired call sites. A registry count of 666 levels is not proof that every control is implemented.
- **Reaper**: policy/contract and security-analysis support, not an independent file-malware engine.
- **Red Sparrow**: content/context triage for manual review, not a malware detector or automatic blocker.
- **Honeypot bridge**: local decoy-event telemetry. An observed request is not proof that a local file is infected.
- **C11 native security contract**: default-deny authorization and quarantine-decision contract. It does not intercept host file opens or process creation.

## Build and run

From the repository root with JDK 21:

```sh
./scripts/unpack-beelzebub-av-source.sh
./apps/beelzebub-av/build.sh
java -jar apps/beelzebub-av/build/beelzebub-av.jar
```

CLI scan:

```sh
java -jar apps/beelzebub-av/build/beelzebub-av.jar --scan ./path/to/scan
```

Run the full Linux regression suite:

```sh
./apps/beelzebub-av/test.sh
```

On Windows CI, the POSIX-only permission probe is skipped because Windows does not expose POSIX file permissions. The scanner self-test, Java compilation, byte-pattern tests, PE tests and context tests still run; the full POSIX permission/security self-test remains required in Linux CI.

## Windows executable package

The Windows workflow builds a portable app-image with a bundled Java runtime and checks both launchers before publishing the artifact:

- `BeelzebubAV.exe` — desktop shell;
- `BAVCLI.exe` — console entry point;
- `BeelzebubAV-Windows-x64.zip` — portable application package.

This is an app-image ZIP, not an MSI installer. The GitHub Actions artifact is the build output; a tagged GitHub Release should only be published after the required tests and independent review pass.

## Security boundary and release status

This is a user-space endpoint scanner and security workbench, not a completed kernel antivirus. It currently does **not** provide:

- a native kernel filesystem minifilter or guaranteed on-access blocking;
- process execution interception/termination;
- process-memory, boot, UEFI, rootkit or kernel-memory inspection;
- system-wide network traffic scanning;
- signed BAV bundle activation or a publisher trust-store;
- a bundled, maintained signed malware-intelligence feed.

The advanced multi-engine path depends on operator-provisioned signed hash intelligence and configured local engines such as ClamAV; missing or invalid required inputs must not produce a clean verdict.

The official PR and CI status are tracked in [PR #474](https://github.com/Ivan-VHS/DAK/pull/474). Do not merge or publish a stable release while required CI or independent review is pending.
