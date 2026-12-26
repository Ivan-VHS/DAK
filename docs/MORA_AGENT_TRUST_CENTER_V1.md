# Mora Agent Trust Center v1

**Status:** implemented as an interactive browser preview inside the Mora shell. Native agent runtime and Capability Broker integration are not implemented by this slice.

## Purpose

Mora Agent Trust Center is the human review surface for agent capability requests. It makes requested authority visible, presents a least-privilege preview policy, and keeps a bounded local record of decisions.

The implementation is intentionally a user-space preview. It does not connect to the DAK kernel, Capability Broker, Capability Ledger, process manager, network service or package manager. It does not execute a requested action.

## Scope delivered

- Mora sidebar and command-palette entry.
- Four capability categories: selected-workspace read, network access, external process launch, and system/package mutation.
- Fail-closed defaults: workspace and network requests require review; process launch and system/package mutation are denied.
- A local request composer, pending queue, explicit approve/deny review, policy matrix and decision journal.
- Versioned browser storage at dak.mora.agent-trust.v1, with bounded request and event history.
- Responsive black/white/yellow presentation, keyboard focus visibility and reduced-motion support.

An approved item is labelled approved_preview. That status records a human decision in the browser only; it is not a capability token, kernel grant, execution receipt or proof that an operation occurred.

## Authority model

The DAK Capability Broker and Capability Ledger remain the authoritative mechanisms for future native enforcement. This interface must not become an alternate authority source.

A future native adapter must submit a typed request containing at least:

- request and agent identity;
- capability identifier and version;
- resource scope and resource generation where applicable;
- requested operation and bounded arguments;
- reason and originating Mora application;
- deadline, cancellation handle and idempotency key.

The native service must authenticate the caller independently of request payloads, validate the registered operation, bind it to the broker's capability catalogue, enforce scope and resource generations, apply resource limits, and append an authoritative event before dispatch. Revocation must invalidate delegated descendants. A UI decision alone must never satisfy these checks.

## Safety invariants

1. No automatic execution follows a user-interface decision.
2. Unknown capabilities and malformed stored state fail closed.
3. Process launch is denied by default; system and package mutation cannot be enabled in this preview.
4. Preview policy values do not alter kernel, service, driver or host permissions.
5. All rendered request text is inserted as text, not interpreted as markup.
6. Browser storage is bounded and local. The module performs no network requests and has no process execution adapter.
7. Native integration requires a separate versioned contract, broker enforcement, IPC integration, tests and target-specific evidence.

## Verification

Run the focused checks from the repository root:

- node --test tests/agent-trust-center.test.mjs
- node --test tests/mora-2027-visual-system.test.mjs tests/desktop-shell-ux-a11y.test.mjs

A passing browser-module test does not establish native runtime integration, kernel enforcement or a booted-system capability.
