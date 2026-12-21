# Product Experience MVP 2027 — DAK / MORA

This is an implementation map, not a claim that every item is complete. DAK is the host shell and should provide coherent navigation and recovery while product-specific applications own their domain state.

## MVP priorities and ownership

| Priority | Capability | DAK / MORA responsibility | Current boundary |
|---|---|---|---|
| P0 | Optimistic response (#19) | Apply local shell preferences immediately and persist locally | No remote mutation is implied |
| P0 | Geometry-aware loading (#22) | Use stable placeholders for genuinely asynchronous shell panels | Do not animate static local panels as if they were loading |
| P0 | Undo (#28) | One toast action and Ctrl/Cmd+Z operate on the same latest reversible shell action | Never reverse external or privileged side effects without a domain-specific compensation |
| P0 | Local-first (#57) | Cache the static PWA shell and retain explicitly local state | The current queue is local-only; it is not a cloud sync engine |
| P0 | Recovery (#64) | Persist settings and keep local shell startup independent of network | File contents remain browser-permission scoped |
| P1 | Layout and depth (#1–2) | Keep list/grid file views, layered surfaces, and responsive shell density | A view mode must preserve the same underlying content |
| P1 | Motion and themes (#16–17, #29) | Respect Reduce Motion and provide light/dark/high-contrast profiles | Shared-element motion only where focus and scroll position survive |
| P2 | Command palette (#31) | Search real shell actions and installed application entries | Commands dispatch existing actions; no dynamic shell execution |
| P2 | AI preview (#41) | Future screen-aware suggestions must show a diff/preview before an action | No autonomous write access to host settings or application data |
| P2 | Semantic search (#43) | Start with indexed local metadata and exact search fallbacks | Do not present lexical matching as semantic retrieval |
| P2 | Empty states/onboarding (#10, #84) | Offer a useful next action or sample workspace, not a blank placeholder | No demo data is inserted into the user's real workspace without consent |

## Undo contract

- The toast button and Ctrl/Cmd+Z share one undo callback.
- Keyboard undo does not intercept native text editing in inputs, textareas, or contenteditable regions.
- Undo is a short-lived compensation for the latest shell action. It does not promise rollback of network calls, file writes, driver operations, or other irreversible effects.
- Every command that can change external state must provide its own domain-level compensation and verification.

## Product allocation

- **DAK shell:** global navigation, layout, local preferences, PWA offline shell, command palette, and reversible shell actions.
- **VentuSample:** local creative sessions, preset history, command search, offline rendering, and parameter-state undo. Generated audio files are not deleted by parameter undo.
- **Reaper Studio:** editor history and command search remain owned by the IDE; source execution and build actions stay explicit.
- **Ynifed / MEMENTO:** record revisions, version checks, and snapshot restore remain owned by their local storage contracts.
- **OPlague:** inspection is non-mutating; AI suggestions may prepare an evidence-backed change preview but cannot bypass the qualified broker and operator approval.
- **Pytyliki:** diagnostics are bounded and evidence-producing; decorative loading states must not imply device tuning or privileged changes.

## Acceptance checks

1. A preference change is visible before any optional network request.
2. A reversible shell action can be restored from either its snackbar or Ctrl/Cmd+Z.
3. Ctrl/Cmd+Z in a text field keeps native text-edit undo behavior.
4. Offline launch renders the cached shell and clearly labels local-only queued state.
5. Reduced-motion and high-contrast preferences survive a restart.
6. A command palette result invokes an existing registered action; it cannot execute arbitrary shell text.
