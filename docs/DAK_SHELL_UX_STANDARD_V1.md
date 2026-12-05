# DAK Shell UX Standard v1 — 55 interaction requirements

**Scope:** MORA desktop shell and DAK ANTHEM mobile shell.  
**Delivery branch:** feat/dak-shell-ux-55.

## Maturity labels

- **UI** — operable in the shell preview/client; not a native OS service.
- **BACKEND** — bounded host-native backend function exists; broader integration may remain incomplete.
- **POLICY** — Reaper validates state/request only; it does not draw pixels or grant privilege.
- **GATE** — requires a native compositor, trusted service, device provider, process/session manager, or OS integration.

## Feature ledger

| # | Requirement | Status | Acceptance boundary |
|---:|---|---|---|
| 1 | Snap-zone preview | POLICY + GATE | Validate edge, screen bounds and zone count; compositor must render preview. |
| 2 | Undo closed/hidden window | UI + GATE | Desktop app dialog can be reopened from Undo; native geometry restoration requires WM transactions. |
| 3 | Hide windows to shelf | GATE | Requires compositor-owned window surfaces. |
| 4 | Scenario workspaces | UI + POLICY | Local profile selection; native window-layout application remains gated. |
| 5 | Dim inactive windows | GATE | Requires compositor focus effects. |
| 6 | Restore monitor geometry | POLICY + GATE | Validate geometry; persistent hotplug restoration needs display service. |
| 7 | Swap window positions | GATE | Requires transactional layout ownership. |
| 8 | Always-on-top pin | GATE | Requires trusted z-order enforcement. |
| 9 | Progress in taskbar | GATE | Needs process-to-shell progress protocol. |
| 10 | Tabs/groups for windows | POLICY + GATE | Owner-bound group validation; actual grouping needs WM. |
| 11 | Shell-wide zoom | UI | Local shell zoom/font scale; cross-app scale needs native metrics service. |
| 12 | Command palette | UI | Desktop and mobile palette, aliases and keyboard activation. |
| 13 | Live window thumbnails | GATE | Needs privacy-safe compositor capture. |
| 14 | Dock autohide | UI + GATE | Preview responds to pointer edge; global dock state requires native shell. |
| 15 | Quiet counters | UI + GATE | Local event state only; system-wide aggregation needs event service. |
| 16 | Switch last two windows | UI + GATE | Browser shell keeps two-app history; true window focus history requires native session service. |
| 17 | Context actions / long press | UI | Local app actions; native window/process actions require broker. |
| 18 | Hot corners | UI + GATE | Desktop preview top-left corner opens the palette; OS-wide edge routing remains gated. |
| 19 | Gesture navigation | UI | Mobile edge-back gesture in PWA; system gestures require input service. |
| 20 | One-hand mode | UI | Mobile shell preference adjusts reachability; full native panels need layout parity. |
| 21 | Live desktop widgets | GATE | No invented data; each widget requires a timestamped trusted provider. |
| 22 | Quick system toggles | UI + GATE | Shell-local toggles; radio/brightness effects require device providers. |
| 23 | Quick Look | BACKEND + GATE | Bounded file listing/search exists; preview handlers for media/PDF/archive are missing. |
| 24 | Undo file operations | BACKEND + GATE | Journal foundations exist; inverse transaction/UI binding remains needed. |
| 25 | Contextual sorting | BACKEND + GATE | Bounded listing exists; date/type/source grouping needs metadata index. |
| 26 | Batch rename preview | BACKEND | Native rename plan builder detects conflicts; verify full transaction UI/tests. |
| 27 | Tags and colour labels | GATE | Requires persistent indexed metadata store. |
| 28 | Copy conflict handling | GATE | Requires atomic replace/rename transaction and conflict UI. |
| 29 | Folder size/free space | BACKEND + GATE | Volume capacity exists; incremental folder scans/cache are incomplete. |
| 30 | Drop Shelf | GATE | Requires safe URI/file reference lifecycle. |
| 31 | Search facets | BACKEND + GATE | Bounded lexical search exists; typed/date/content facets need an index. |
| 32 | Busy removable media explanation | GATE | Requires open-handle ownership and safe-eject service. |
| 33 | Skeleton directory loading | GATE | Requires an asynchronous file provider; the current shell does not fabricate a loading skeleton. |
| 34 | Grouped notifications | UI + GATE | Local grouping/history; system notification daemon is not connected. |
| 35 | Focus profiles | UI | Local focus timer; exceptions by contact/app require native identity providers. |
| 36 | Notification digest | GATE | Scheduling and delivery need a system service. |
| 37 | Inline notification actions | GATE | Needs authenticated app identity and action capabilities. |
| 38 | Quiet during screen share | GATE | Requires trusted sharing state from compositor/session service. |
| 39 | Notification history | UI + BACKEND | Mobile local history; bounded native journal exists. |
| 40 | Quiet sounds/haptics | GATE | Requires audio and haptic providers. |
| 41 | Per-app rate limits | POLICY + GATE | Needs authenticated sender and daemon-side accounting. |
| 42 | Timed Do Not Disturb | UI + POLICY | Local timer plus quiet-period validation. |
| 43 | Duplicate alert suppression | POLICY + GATE | Needs stable event identity and daemon deduplication. |
| 44 | Calm lock screen | GATE | Requires greeter, secure input and privacy filters. |
| 45 | Search settings by synonyms | UI | Command palette uses natural aliases for common shell controls. |
| 46 | Reset one settings category | GATE | Requires schema-versioned native preferences and rollback. |
| 47 | Live setting preview | UI | Theme, contrast, motion and scale apply locally. |
| 48 | Reduced motion/high contrast | UI + POLICY | Shell preview and validated profiles; native assistive integration remains gated. |
| 49 | Remappable keys/gestures | POLICY + GATE | Policy can validate conflicts; remapping editor/input router remain needed. |
| 50 | Battery/resource diagnostics | BACKEND | Host snapshots/process inventory exist; live power attribution needs provider. |
| 51 | Careful power saver | UI + GATE | Shell reduces decorative work; process/sync scheduling needs native power manager. |
| 52 | Actionable errors | UI + GATE | Preview errors are readable; OS-wide error/retry registry needs service contract. |
| 53 | Progressive disclosure | UI | Advanced controls live in secondary quick-action/settings surfaces. |
| 54 | Fast profile/user switch | UI + GATE | Preview profile selection only; secure multi-user switching requires session isolation. |
| 55 | Local settings backup | UI | Bounded JSON export/import contains preferences only, not secrets or application data. |

## Implemented shell-preview behaviors

The desktop and mobile preview assets add a command palette, local quick controls, preference persistence, undo affordances, context actions, focus timer, accessibility controls, zoom/scaling and bounded settings backup. Mobile adds long-press app actions, edge-back navigation and a local operation queue. The queue is explicitly local-only; no network transport is attempted without a trusted DAK host capability.

## Safety and privacy invariants

1. An optimistic UI change is never described as server-synchronized. Local queue items remain local until an authenticated host transport performs idempotent delivery.
2. Undo records are bounded by owner, action, creation/expiry and reversibility. Undo must restore model state, not merely dismiss a toast.
3. UI controls cannot manufacture device, driver, kernel, process or network authority.
4. Settings backup excludes secrets, notification payloads and app data.
5. Demo resource cards remain labelled as preview data until a live provider returns a timestamped sample.
6. Reduced-motion preference suppresses nonessential animation without hiding status or focus changes.

## Release acceptance

- Desktop and mobile assets load offline from their own origin and are included in the PWA service-worker manifest.
- Keyboard users can open/close the palette and reach commands; touch targets and edge-back remain predictable on mobile.
- Preferences survive reload where local storage is available; storage errors degrade without crashing the shell.
- Preference import rejects oversized, malformed or unsupported data.
- No control claims to change radios, drivers, processes, boot state, compositor surfaces or background transport without its native provider.
- The cross-platform policy fixture parses and passes on both Reaper reference engines.
- Browser JavaScript syntax checks pass under the repository's supported Node runtime.
