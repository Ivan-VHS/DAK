# DAK Applications and Shell Surfaces

This index separates running applications, native host surfaces, browser previews and design-only concepts. A command deck is an operator-workbench contract; it does not itself implement a screen or grant capabilities.

| Surface | Owner folder | Purpose | Maturity |
|---|---|---|---|
| DuckCut | [apps/duckcut](duckcut/README.md) | Simple multitrack video editor with Reaper `.rpr` projects and FFmpeg rendering | Functional user-space v1; host codecs required |
| Beelzebub AV | [apps/beelzebub-av](beelzebub-av/README.md) | Unified local scanner, quarantine, host firewall adapter and native DAK IPv4/UDP policy hooks | Functional Java 21 workbench; partial kernel policy hooks; no operational NIC driver or BAV IPC broker |
| Digital Necropolis | [apps/digital-necropolis](digital-necropolis/README.md) | Versioned artifact archive and recovery policy | Reaper policy/view models present; trusted durable providers pending |
| Школа Порог | [mobile-dak/apps/porog](../mobile-dak/apps/porog/README.md) | Обучение графике, иллюстрации и концепт-арту; 12 модулей и локальный прогресс | Browser/PWA app integrated into MORA and DAK ANTHEM Mobile |
| Native DAK Desktop | [desktop-native](../desktop-native/README.md) | Qt 6 native desktop shell and host adapters | Native target; host capabilities remain provider-dependent |
| DAK Sovereign Application Suite | [docs/DAK_SOVEREIGN_APPLICATION_SUITE_V1.md](../docs/DAK_SOVEREIGN_APPLICATION_SUITE_V1.md) | Ten native Mora applications: monitoring, media, integrity, recovery, power preferences, trust pacts, driver descriptors, Reaper IDE, inventory and command palette | Native Qt host workbenches; privileged/kernel providers remain separately gated |
| Browser Desktop Preview | [desktop](../desktop/README.md) | Local browser preview of shell UX and Newsroom | Preview only; not the native shell |
| DAK ANTHEM Mobile | [mobile](../mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md) | Mobile UI and interaction visual system | Design concept/profile only |

## Folder Command Decks

- [DuckCut video editor](duckcut/README.md)
- [Beelzebub AV](beelzebub-av/COMMAND_DECK.md)
- [Digital Necropolis](digital-necropolis/COMMAND_DECK.md)
- [Native DAK Desktop](../desktop-native/COMMAND_DECK.md)
- [Browser Desktop Preview](../desktop/COMMAND_DECK.md)
- [DAK ANTHEM Mobile](../mobile/COMMAND_DECK.md)

Every deck uses the same three-region contract: left Capability Index, center Context Workbench, right Live State / Schema / Execution Log. Evidence states remain distinct: Observed, Derived, Pending and Unknown.

## Safety and truthfulness

- Never present browser-demo metrics as host telemetry.
- Hardware inventory is read-only unless a specific native API exposes a separately confirmed action.
- Driver state changes, vibration and audio output require explicit operator confirmation and host authorization.
- Archived payloads are not executed during indexing; Digital Necropolis must wait for trusted storage, digest, signature, journal and IPC adapters before claiming durable archive operations.
- Beelzebub AV remains a user-space scanner; findings are evidence, not a malware-prevention guarantee.
- Mobile artwork and view models are design artifacts until a native mobile implementation is built and tested.


## Glassinecracks — native alarm clock

[Glassinecracks](glassinecracks/README.md) is the native alarm-clock implementation of the existing `dak.clock` application. It uses Qt 6 Widgets and Qt Multimedia, with local alarm persistence, one-shot schedules, weekday recurrence, snooze/dismiss controls and optional system-tray residency. It does not create a second clock application.

Build and test:

~~~sh
cmake -S apps/glassinecracks -B build/glassinecracks -DCMAKE_BUILD_TYPE=Release
cmake --build build/glassinecracks --parallel
ctest --test-dir build/glassinecracks --output-on-failure
~~~

The separate `dak.browser` contract remains the Web Browser application. Glassinecracks does not contain a browser engine or request network permissions.

System wake and powered-off wake are not implemented. The process must remain running, and the DAK `dak.clock.v1` / `dak.notifications.v1` providers still need native integration before release.

